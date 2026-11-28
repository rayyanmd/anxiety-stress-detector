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
    c = Calibrator(duration_s=60.0, min_samples=60)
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


def test_calibrator_needs_enough_samples():
    c = Calibrator(duration_s=60.0, min_samples=150)
    for t in range(0, 61, 1):           # hanya 61 sampel dalam 60 s
        c.add(15.0, 0.3, 0.02, float(t))
    assert not c.ready(60.0)


def test_calibrator_restarts_after_face_gap():
    c = Calibrator(duration_s=60.0, min_samples=10, max_gap_s=5.0)
    c.add(15.0, 0.3, 0.02, 0.0)
    c.add(15.0, 0.3, 0.02, 1.0)
    for i in range(60):                  # wajah hilang 10 s lalu kembali
        c.add(15.0, 0.3, 0.02, 11.0 + i)
    assert not c.ready(70.0)             # baru 59 s sejak mulai ulang
    c.add(15.0, 0.3, 0.02, 71.0)
    assert c.ready(71.0)


def test_calibrator_remaining():
    c = Calibrator(duration_s=60.0)
    assert c.remaining(0.0) == pytest.approx(60.0)
    c.add(15.0, 0.3, 0.02, 10.0)
    assert c.remaining(40.0) == pytest.approx(30.0)
