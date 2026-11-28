import pytest

from stress_cv.scoring import Baseline, Calibrator, cv_stress_score

BASE = Baseline(blink_rate=15.0, brow=0.30, motion=0.02)


def test_score_at_baseline_is_zero():
    assert cv_stress_score(15.0, 0.30, 0.02, BASE) == pytest.approx(0.0)


def test_score_max():
    assert cv_stress_score(30.0, 0.255, 0.06, BASE) == pytest.approx(1.0)


def test_score_partial():
    assert cv_stress_score(22.5, 0.30, 0.02, BASE) == pytest.approx(0.2)


def test_score_below_baseline_clamped_to_zero():
    assert cv_stress_score(5.0, 0.40, 0.0, BASE) == pytest.approx(0.0)


def test_low_baseline_floor():
    base = Baseline(blink_rate=2.0, brow=0.30, motion=0.02)
    assert cv_stress_score(7.0, 0.30, 0.02, base) == pytest.approx(0.4)


def test_calibrator_baseline_and_ready():
    c = Calibrator(duration_s=60.0)
    for t in range(60):
        c.add(blink_rate=float(t), brow=0.3, motion=0.01 if t % 2 else 0.03, t=float(t))
    assert not c.ready(59.0)
    assert c.ready(60.0)
    b = c.baseline()
    # Laju kedip memakai jendela 60 s yang baru penuh di akhir kalibrasi,
    # jadi baseline kedip = sampel terakhir, bukan median dari nilai yang masih naik.
    assert b.blink_rate == pytest.approx(59.0)
    assert b.brow == pytest.approx(0.3)
    assert b.motion == pytest.approx(0.02)


def test_calibrator_empty_not_ready():
    assert not Calibrator().ready(1000.0)
