"""Loop CV: baca stream ESP32-CAM, hitung skor stres, kirim balik ke ESP32.

Pemakaian: .venv/bin/python run.py --esp http://192.168.1.50 [--fps 10] [--show] [--capture]
Default memakai stream MJPEG (port 81); --capture memakai /capture per foto (lambat).
"""
from __future__ import annotations

import argparse
import csv
import time
from datetime import datetime
from pathlib import Path

from stress_cv.client import EspClient
from stress_cv.features import BlinkCounter, HeadMotion, RollingMedian, process_frame
from stress_cv.landmarker import MediaPipeDetector
from stress_cv.scoring import Calibrator, cv_stress_score
from stress_cv.stream import MjpegStream

LOG_FIELDS = ["waktu", "state", "fused", "cv", "temp", "hum", "dark", "lastYes"]


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--esp", required=True, help="URL ESP32, mis. http://192.168.1.50")
    ap.add_argument("--fps", type=float, default=10.0, help="batas atas frame diproses per detik")
    ap.add_argument("--show", action="store_true", help="tampilkan jendela preview")
    ap.add_argument("--capture", action="store_true", help="pakai /capture per foto, bukan stream")
    args = ap.parse_args()

    esp = EspClient(args.esp)
    stream = None if args.capture else MjpegStream(args.esp)
    next_frame = esp.fetch_frame if stream is None else (lambda: stream.take(timeout=2.0))
    detect = MediaPipeDetector()
    blinks, head, calib, brow_med = BlinkCounter(), HeadMotion(), Calibrator(60.0), RollingMedian(5)
    baseline = None

    log_dir = Path(__file__).resolve().parent / "logs"
    log_dir.mkdir(exist_ok=True)
    log_path = log_dir / f"session-{datetime.now():%Y-%m-%d}.csv"
    new_file = not log_path.exists()
    log_file = open(log_path, "a", newline="")
    writer = csv.DictWriter(log_file, fieldnames=LOG_FIELDS)
    if new_file:
        writer.writeheader()

    period = 1.0 / args.fps
    last_log = 0.0
    last_msg = ""
    print(f"Terhubung ke {stream.url if stream else args.esp + '/capture'}. Log: {log_path}")
    try:
        while True:
            t0 = time.monotonic()
            score = None
            jpeg = next_frame()
            f = process_frame(jpeg, detect) if jpeg is not None else None
            if f is None:
                head.reset()
                msg = ("kamera off / ESP tidak terjangkau (normal saat kuesioner)" if jpeg is None
                       else "wajah tidak terdeteksi")
            else:
                blinks.update(f.ear, t0)
                head.update(f.nose, f.interocular, t0)
                brow = brow_med.update(f.brow)
                rate, motion = blinks.rate_per_min(t0), head.motion(t0)
                if baseline is None:
                    calib.add(rate, brow, motion, t0)
                    if calib.ready(t0):
                        baseline = calib.baseline()
                        print(f"Baseline siap: {baseline}")
                    msg = f"Kalibrasi... duduk santai ({calib.remaining(t0):.0f}s)"
                else:
                    score = cv_stress_score(rate, brow, motion, baseline)
                    esp.post_score(score)
                    msg = f"skor {score:.2f} | kedip {rate:.0f}/mnt alis {brow:.3f} gerak {motion:.3f}"
            if msg != last_msg or score is not None:
                print(msg)
                last_msg = msg

            if args.show and jpeg is not None:
                _show(jpeg, msg)

            if t0 - last_log >= 10:
                last_log = t0
                st = esp.status()
                if st:
                    writer.writerow({"waktu": datetime.now().isoformat(timespec="seconds"),
                                     **{k: st.get(k) for k in LOG_FIELDS[1:]}})
                    log_file.flush()

            time.sleep(max(0.0, period - (time.monotonic() - t0)))
    except KeyboardInterrupt:
        pass
    finally:
        log_file.close()
        if stream:
            stream.close()


def _show(jpeg: bytes, text: str) -> None:
    import cv2
    import numpy as np

    img = cv2.imdecode(np.frombuffer(jpeg, np.uint8), cv2.IMREAD_COLOR)
    if img is None:
        return
    cv2.putText(img, text[:48], (4, 16), cv2.FONT_HERSHEY_SIMPLEX, 0.4, (0, 255, 0), 1)
    cv2.imshow("Stress CV", img)
    if cv2.waitKey(1) & 0xFF == ord("q"):
        raise KeyboardInterrupt


if __name__ == "__main__":
    main()
