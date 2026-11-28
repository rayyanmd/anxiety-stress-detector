"""Indikator stres dari landmark wajah MediaPipe (478 titik)."""
from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from typing import Callable, Optional

import cv2
import numpy as np

LEFT_EYE = [33, 160, 158, 133, 153, 144]
RIGHT_EYE = [362, 385, 387, 263, 373, 380]
BROW_INNER = (55, 285)
EYE_OUTER = (33, 263)
NOSE_TIP = 1

BLINK_EAR_THRESHOLD = 0.21
BLINK_MIN_FRAMES = 2
BLINK_WINDOW_S = 60.0
MOTION_WINDOW_S = 10.0

# Detektor: menerima gambar RGB (H, W, 3) dan mengembalikan landmark (N, 2) piksel, atau None.
Detector = Callable[[np.ndarray], Optional[np.ndarray]]


def _dist(a: np.ndarray, b: np.ndarray) -> float:
    return float(np.linalg.norm(np.asarray(a, float) - np.asarray(b, float)))


def eye_aspect_ratio(pts: np.ndarray, idx: list[int]) -> float:
    p1, p2, p3, p4, p5, p6 = (pts[i] for i in idx)
    return (_dist(p2, p6) + _dist(p3, p5)) / (2.0 * _dist(p1, p4))


def brow_ratio(pts: np.ndarray) -> float:
    return _dist(pts[BROW_INNER[0]], pts[BROW_INNER[1]]) / _dist(pts[EYE_OUTER[0]], pts[EYE_OUTER[1]])


class BlinkCounter:
    def __init__(self) -> None:
        self._low_frames = 0
        self._blinks: deque[float] = deque()

    def update(self, ear: float, t: float) -> None:
        if ear < BLINK_EAR_THRESHOLD:
            self._low_frames += 1
            return
        if self._low_frames >= BLINK_MIN_FRAMES:
            self._blinks.append(t)
        self._low_frames = 0

    def rate_per_min(self, now: float) -> float:
        while self._blinks and now - self._blinks[0] > BLINK_WINDOW_S:
            self._blinks.popleft()
        return float(len(self._blinks)) * 60.0 / BLINK_WINDOW_S


class HeadMotion:
    def __init__(self) -> None:
        self._prev: Optional[tuple[float, float]] = None
        self._steps: deque[tuple[float, float]] = deque()  # (t, perpindahan ternormalisasi)

    def update(self, nose_xy: tuple[float, float], interocular: float, t: float) -> None:
        if self._prev is not None and interocular > 0:
            self._steps.append((t, _dist(nose_xy, self._prev) / interocular))
        self._prev = nose_xy

    def motion(self, now: float) -> float:
        while self._steps and now - self._steps[0][0] > MOTION_WINDOW_S:
            self._steps.popleft()
        if not self._steps:
            return 0.0
        return float(np.mean([d for _, d in self._steps]))


@dataclass
class FrameFeatures:
    ear: float
    brow: float
    nose: tuple[float, float]
    interocular: float


def process_frame(jpeg: bytes, detect: Detector) -> Optional[FrameFeatures]:
    img = cv2.imdecode(np.frombuffer(jpeg, np.uint8), cv2.IMREAD_COLOR) if jpeg else None
    if img is None:
        return None
    pts = detect(cv2.cvtColor(img, cv2.COLOR_BGR2RGB))
    if pts is None:
        return None
    ear = (eye_aspect_ratio(pts, LEFT_EYE) + eye_aspect_ratio(pts, RIGHT_EYE)) / 2.0
    nose = (float(pts[NOSE_TIP][0]), float(pts[NOSE_TIP][1]))
    return FrameFeatures(ear, brow_ratio(pts), nose, _dist(pts[EYE_OUTER[0]], pts[EYE_OUTER[1]]))
