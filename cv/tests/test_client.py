import requests

from stress_cv.client import EspClient


class FakeResp:
    def __init__(self, status, content=b"", js=None):
        self.status_code = status
        self.content = content
        self._js = js

    def json(self):
        if self._js is None:
            raise ValueError("no json")
        return self._js


def test_fetch_frame_ok(monkeypatch):
    calls = []
    monkeypatch.setattr(requests, "get", lambda url, **kw: calls.append((url, kw)) or FakeResp(200, b"JPEG"))
    assert EspClient("http://esp").fetch_frame() == b"JPEG"
    assert calls[0][0] == "http://esp/capture"
    assert calls[0][1]["timeout"] == 2.0


def test_fetch_frame_503_returns_none(monkeypatch):
    monkeypatch.setattr(requests, "get", lambda url, **kw: FakeResp(503, b"camera off"))
    assert EspClient("http://esp").fetch_frame() is None


def test_post_score_formats_url(monkeypatch):
    calls = []
    monkeypatch.setattr(requests, "get", lambda url, **kw: calls.append((url, kw)) or FakeResp(200, b"ok"))
    assert EspClient("http://esp/").post_score(0.7234) is True
    assert calls[0][0] == "http://esp/cv"
    assert calls[0][1]["params"] == {"score": "0.723"}


def test_post_score_swallows_connection_error(monkeypatch):
    def boom(url, **kw):
        raise requests.ConnectionError("down")
    monkeypatch.setattr(requests, "get", boom)
    c = EspClient("http://esp")
    assert c.post_score(0.5) is False
    assert c.fetch_frame() is None
    assert c.status() is None


def test_status_parses_json(monkeypatch):
    monkeypatch.setattr(requests, "get", lambda url, **kw: FakeResp(200, b"{}", {"state": "MONITORING"}))
    assert EspClient("http://esp").status() == {"state": "MONITORING"}


def test_status_bad_json_returns_none(monkeypatch):
    monkeypatch.setattr(requests, "get", lambda url, **kw: FakeResp(200, b"garbage"))
    assert EspClient("http://esp").status() is None
