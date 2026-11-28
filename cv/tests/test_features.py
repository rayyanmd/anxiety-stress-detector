import cv2
import numpy as np
import pytest

from stress_cv.features import (
    BlinkCounter,
    FrameFeatures,
    HeadMotion,
    LEFT_EYE,
    brow_ratio,
    eye_aspect_ratio,
    process_frame,
)


def test_ear_known_value():
    pts = np.zeros((478, 2))
    # p1..p6 untuk indeks LEFT_EYE
    for i, xy in zip(LEFT_EYE, [(0, 0), (1, 1), (3, 1), (4, 0), (3, -1), (1, -1)]):
        pts[i] = xy
    assert eye_aspect_ratio(pts, LEFT_EYE) == pytest.approx(0.5)


def test_brow_ratio():
    pts = np.zeros((478, 2))
    pts[55], pts[285] = (3, 0), (5, 0)   # alis dalam berjarak 2
    pts[33], pts[263] = (0, 5), (8, 5)   # sudut mata luar berjarak 8
    assert brow_ratio(pts) == pytest.approx(0.25)


def _feed(counter, ears):
    for i, e in enumerate(ears):
        counter.update(e, i * 0.2)


def test_blink_counted_once():
    c = BlinkCounter()
    _feed(c, [0.3, 0.15, 0.15, 0.3])
    assert c.rate_per_min(1.0) == 1




def test_blink_window_expires():
    c = BlinkCounter()
    _feed(c, [0.3, 0.15, 0.15, 0.3])
    assert c.rate_per_min(61) == 0




def test_head_motion_window_expires():
    h = HeadMotion()
    for i in range(5):
        h.update((float(i), 0.0), 10.0, i * 0.2)
    assert h.motion(20.0) == 0.0


def _jpeg(img):
    ok, buf = cv2.imencode(".jpg", img)
    assert ok
    return buf.tobytes()


def test_process_frame_no_face_returns_none():
    black = _jpeg(np.zeros((240, 320, 3), np.uint8))
    assert process_frame(black, lambda rgb: None) is None


def test_process_frame_corrupt_bytes_returns_none():
    called = []
    assert process_frame(b"xx", lambda rgb: called.append(1)) is None
    assert called == []


def test_process_frame_with_face():
    pts = np.zeros((478, 2))
    for i, xy in zip(LEFT_EYE, [(0, 0), (1, 1), (3, 1), (4, 0), (3, -1), (1, -1)]):
        pts[i] = xy
    from stress_cv.features import RIGHT_EYE
    for i, xy in zip(RIGHT_EYE, [(10, 0), (11, 1), (13, 1), (14, 0), (13, -1), (11, -1)]):
        pts[i] = xy
    pts[33], pts[263] = (0, 0), (14, 0)
    pts[55], pts[285] = (5, -3), (9, -3)
    pts[1] = (7, 4)
    seen = {}

    def detect(rgb):
        seen["shape"] = rgb.shape
        return pts

    f = process_frame(_jpeg(np.zeros((240, 320, 3), np.uint8)), detect)
    assert isinstance(f, FrameFeatures)
    assert seen["shape"] == (240, 320, 3)
    assert f.ear == pytest.approx(0.5)
    assert f.brow == pytest.approx(4 / 14)
    assert f.nose == (7.0, 4.0)
    assert f.interocular == pytest.approx(14.0)


def test_head_motion_is_velocity():
    # 1 px per 0.2 s, interocular 10 -> 0.1 per frame = 0.5 per detik
    h = HeadMotion()
    for i in range(20):
        h.update((float(i), 0.0), 10.0, i * 0.2)
    assert h.motion(3.8) == pytest.approx(0.5)


def test_head_motion_gap_not_counted_as_jump():
    h = HeadMotion()
    h.update((0.0, 0.0), 10.0, 0.0)
    h.update((0.0, 0.0), 10.0, 0.2)
    h.update((50.0, 0.0), 10.0, 5.0)   # wajah muncul lagi setelah 4.8 s di tempat lain
    h.update((50.0, 0.0), 10.0, 5.2)
    assert h.motion(5.2) == pytest.approx(0.0)


def test_head_motion_reset_drops_prev():
    h = HeadMotion()
    h.update((0.0, 0.0), 10.0, 0.0)
    h.reset()
    h.update((50.0, 0.0), 10.0, 0.2)
    h.update((50.0, 0.0), 10.0, 0.4)
    assert h.motion(0.4) == pytest.approx(0.0)


def test_single_low_frame_is_blink_at_5fps():
    c = BlinkCounter()
    _feed(c, [0.3, 0.15, 0.3])
    assert c.rate_per_min(1.0) == 1


def test_rolling_median_smooths_jitter():
    from stress_cv.features import RollingMedian
    m = RollingMedian(5)
    for v in [0.30, 0.30, 0.10, 0.30, 0.30]:
        out = m.update(v)
    assert out == pytest.approx(0.30)


def test_process_frame_degenerate_landmarks_returns_none():
    pts = np.zeros((478, 2))  # semua titik sama -> pembagi nol
    assert process_frame(_jpeg(np.zeros((240, 320, 3), np.uint8)), lambda rgb: pts) is None
