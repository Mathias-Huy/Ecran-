"""Spotify Web API wrapper: now-playing + playback transport.

Requires a Spotify Premium account (the Web API playback endpoints are
Premium-only) and an active Spotify session on some device (desktop app,
phone...) - it remote-controls an existing playback, it doesn't start
audio out of nowhere on a device with nothing open.
"""
import spotipy
from spotipy.oauth2 import SpotifyOAuth

SCOPE = "user-read-playback-state user-modify-playback-state user-read-currently-playing"
CACHE_PATH = ".cache-spotify"


def build_client(config):
    auth_manager = SpotifyOAuth(
        client_id=config["spotify"]["client_id"],
        client_secret=config["spotify"]["client_secret"],
        redirect_uri=config["spotify"]["redirect_uri"],
        scope=SCOPE,
        cache_path=CACHE_PATH,
        open_browser=False,
    )
    return spotipy.Spotify(auth_manager=auth_manager)


class SpotifyControl:
    def __init__(self, config):
        self._sp = build_client(config)

    def now_playing(self):
        playback = self._sp.current_playback()
        if not playback or not playback.get("item"):
            return {"is_playing": False, "track": None, "artist": None}

        item = playback["item"]
        return {
            "is_playing": playback.get("is_playing", False),
            "track": item["name"],
            "artist": ", ".join(a["name"] for a in item["artists"]),
            "progress_ms": playback.get("progress_ms", 0),
            "duration_ms": item.get("duration_ms", 0),
        }

    def play(self):
        self._sp.start_playback()

    def pause(self):
        self._sp.pause_playback()

    def next(self):
        self._sp.next_track()

    def previous(self):
        self._sp.previous_track()
