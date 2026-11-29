from stress_cv.stream import MjpegStream, split_jpegs, stream_url

A = b"\xff\xd8AAA\xff\xd9"
B = b"\xff\xd8BB\xff\xd9"


def test_split_jpegs_extracts_complete_frames_and_keeps_partial():
    buf = b"--frame\r\nContent-Type: image/jpeg\r\n\r\n" + A + b"\r\n--frame\r\n\r\n" + B + b"\r\n--fr\xff\xd8CC"
    frames, rest = split_jpegs(buf)
    assert frames == [A, B]
    assert rest == b"\xff\xd8CC"


def test_split_jpegs_without_start_marker_drops_bytes():
    assert split_jpegs(b"--frame\r\n") == ([], b"")


def test_split_jpegs_keeps_trailing_ff_that_may_start_a_frame():
    assert split_jpegs(b"hdr\xff") == ([], b"\xff")


def test_stream_url_uses_port_81():
    assert stream_url("http://192.168.0.109") == "http://192.168.0.109:81/stream"
    assert stream_url("http://192.168.0.109:80/") == "http://192.168.0.109:81/stream"


def test_take_returns_each_new_frame_once():
    s = MjpegStream("http://esp", start=False)
    s.feed(A)
    s.feed(B)
    assert s.take(timeout=0.01) == B  # frame lama dilewati: selalu yang terbaru
    assert s.take(timeout=0.01) is None
