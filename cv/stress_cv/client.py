"""Klien HTTP ke ESP32-CAM. Semua error jaringan ditelan: WiFi putus tidak boleh crash."""
from __future__ import annotations

from typing import Optional

import requests


class EspClient:
    def __init__(self, base_url: str, timeout: float = 2.0) -> None:
        self.base_url = base_url.rstrip("/")
        self.timeout = timeout

    def _get(self, path: str, params: Optional[dict] = None):
        try:
            r = requests.get(f"{self.base_url}{path}", params=params, timeout=self.timeout)
        except requests.RequestException:
            return None
        return r if r.status_code == 200 else None

    def fetch_frame(self) -> Optional[bytes]:
        r = self._get("/capture")
        return r.content if r is not None else None

    def post_score(self, score: float) -> bool:
        return self._get("/cv", {"score": f"{score:.3f}"}) is not None

    def status(self) -> Optional[dict]:
        r = self._get("/status")
        if r is None:
            return None
        try:
            return r.json()
        except ValueError:
            return None
