"""Pembaca stream MJPEG dari ESP32-CAM (http://<ip>:81/stream).

Satu koneksi tetap terbuka dan frame dikirim terus, jauh lebih cepat daripada
memanggil /capture per foto. Thread latar membaca stream dan hanya menyimpan
frame terbaru; error jaringan ditelan dan koneksi dicoba ulang.
"""
from __future__ import annotations

import threading
import time
from typing import List, Optional, Tuple
from urllib.parse import urlsplit

import requests

SOI, EOI = b"\xff\xd8", b"\xff\xd9"
MAX_BUFFER = 512 * 1024


def split_jpegs(buf: bytes) -> Tuple[List[bytes], bytes]:
    """Pisahkan JPEG utuh (SOI..EOI) dari buffer; sisanya dikembalikan."""
    frames = []
    while True:
        s = buf.find(SOI)
        if s < 0:
            return frames, (b"\xff" if buf.endswith(b"\xff") else b"")
        e = buf.find(EOI, s + 2)
        if e < 0:
            return frames, buf[s:]
        frames.append(buf[s:e + 2])
        buf = buf[e + 2:]


def stream_url(base_url: str) -> str:
    parts = urlsplit(base_url)
    return f"{parts.scheme}://{parts.hostname}:81/stream"


class MjpegStream:
    def __init__(self, base_url: str, start: bool = True) -> None:
        self.url = stream_url(base_url)
        self._cond = threading.Condition()
        self._frame: Optional[bytes] = None
        self._stop = False
        if start:
            threading.Thread(target=self._run, daemon=True).start()

    def feed(self, frame: bytes) -> None:
        with self._cond:
            self._frame = frame
            self._cond.notify_all()

    def take(self, timeout: float = 1.0) -> Optional[bytes]:
        """Frame terbaru yang belum diambil; None bila tidak ada dalam `timeout` detik."""
        with self._cond:
            if self._frame is None:
                self._cond.wait(timeout)
            frame, self._frame = self._frame, None
            return frame

    def close(self) -> None:
        self._stop = True

    def _run(self) -> None:
        while not self._stop:
            try:
                with requests.get(self.url, stream=True, timeout=(3, 5)) as r:
                    if r.status_code != 200:
                        raise requests.RequestException(f"HTTP {r.status_code}")
                    buf = b""
                    for chunk in r.iter_content(4096):
                        if self._stop:
                            return
                        frames, buf = split_jpegs(buf + chunk)
                        if frames:
                            self.feed(frames[-1])
                        if len(buf) > MAX_BUFFER:
                            buf = b""
            except requests.RequestException:
                pass
            time.sleep(1.0)
