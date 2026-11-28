"""Skor stres 0..1 relatif terhadap baseline pribadi."""
from __future__ import annotations

from dataclasses import dataclass
from statistics import median
from typing import Optional


@dataclass
class Baseline:
    blink_rate: float
    brow: float
    motion: float


def _clamp01(x: float) -> float:
    return 0.0 if x < 0 else 1.0 if x > 1 else x


def cv_stress_score(blink_rate: float, brow: float, motion: float, base: Baseline) -> float:
    b = _clamp01((blink_rate - base.blink_rate) / max(base.blink_rate, 5.0))
    f = _clamp01((base.brow - brow) / (0.15 * base.brow))
    m = _clamp01((motion - base.motion) / (2.0 * max(base.motion, 0.01)))
    return 0.4 * b + 0.35 * f + 0.25 * m


class Calibrator:
    def __init__(self, duration_s: float = 60.0) -> None:
        self.duration_s = duration_s
        self._start: Optional[float] = None
        self._samples: list[tuple[float, float, float]] = []

    def add(self, blink_rate: float, brow: float, motion: float, t: float) -> None:
        if self._start is None:
            self._start = t
        self._samples.append((blink_rate, brow, motion))

    def ready(self, now: float) -> bool:
        return self._start is not None and now - self._start >= self.duration_s

    def baseline(self) -> Baseline:
        # Laju kedip baru valid setelah jendela 60 s penuh -> pakai sampel terakhir.
        cols = list(zip(*self._samples))
        return Baseline(cols[0][-1], median(cols[1]), median(cols[2]))
