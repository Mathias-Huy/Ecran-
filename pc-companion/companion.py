"""Local HTTP bridge: ESP32 dashboard -> Discord global keybinds.

Run on the Windows PC that has Discord open. Must run elevated (as
Administrator) because the `keyboard` library needs a global hook to send
keystrokes. See README.md for setup.
"""
import json
from pathlib import Path

import keyboard
from flask import Flask, request, jsonify
from spotipy.exceptions import SpotifyException

import audio_output
import volume_mixer
from spotify_control import SpotifyControl

CONFIG_PATH = Path(__file__).parent / "config.json"

if not CONFIG_PATH.exists():
    raise SystemExit(
        "config.json not found. Copy config.example.json to config.json "
        "and fill in your shared_token + hotkeys first."
    )

config = json.loads(CONFIG_PATH.read_text())

app = Flask(__name__)

_spotify = None
if config.get("spotify", {}).get("client_id"):
    _spotify = SpotifyControl(config)


def _authorized(req) -> bool:
    auth = req.headers.get("Authorization", "")
    return auth == f"Bearer {config['shared_token']}"


def _trigger(action: str):
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401

    combo = config["hotkeys"].get(action)
    if not combo:
        return jsonify(error=f"no hotkey configured for '{action}'"), 500

    keyboard.send(combo)
    return jsonify(status="ok", action=action, combo=combo)


@app.route("/discord/mute", methods=["POST"])
def mute():
    return _trigger("mute")


@app.route("/discord/deafen", methods=["POST"])
def deafen():
    return _trigger("deafen")


@app.route("/discord/disconnect", methods=["POST"])
def disconnect():
    return _trigger("disconnect")


@app.route("/health", methods=["GET"])
def health():
    return jsonify(status="ok")


# --- Spotify ---

def _spotify_or_error():
    if _spotify is None:
        return None, (jsonify(error="spotify not configured, see config.json"), 500)
    return _spotify, None


@app.route("/spotify/now-playing", methods=["GET"])
def spotify_now_playing():
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    spotify, err = _spotify_or_error()
    if err:
        return err
    try:
        return jsonify(**spotify.now_playing())
    except SpotifyException as exc:
        return jsonify(error=str(exc)), 502


def _spotify_transport(action_name: str):
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    spotify, err = _spotify_or_error()
    if err:
        return err
    try:
        getattr(spotify, action_name)()
        return jsonify(status="ok")
    except SpotifyException as exc:
        # Most common cause: no active Spotify device / not Premium.
        return jsonify(error=str(exc)), 502


@app.route("/spotify/play", methods=["POST"])
def spotify_play():
    return _spotify_transport("play")


@app.route("/spotify/pause", methods=["POST"])
def spotify_pause():
    return _spotify_transport("pause")


@app.route("/spotify/next", methods=["POST"])
def spotify_next():
    return _spotify_transport("next")


@app.route("/spotify/previous", methods=["POST"])
def spotify_previous():
    return _spotify_transport("previous")


# --- Volume mixer ---

@app.route("/mixer/sessions", methods=["GET"])
def mixer_sessions():
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    return jsonify(sessions=volume_mixer.list_sessions())


@app.route("/mixer/session/<int:pid>/volume", methods=["POST"])
def mixer_set_volume(pid):
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    value = request.get_json(force=True).get("value")
    if value is None:
        return jsonify(error="missing 'value'"), 400
    ok = volume_mixer.set_session_volume(pid, int(value))
    return jsonify(status="ok") if ok else (jsonify(error="pid not found"), 404)


@app.route("/mixer/session/<int:pid>/mute", methods=["POST"])
def mixer_set_mute(pid):
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    muted = request.get_json(force=True).get("muted")
    if muted is None:
        return jsonify(error="missing 'muted'"), 400
    ok = volume_mixer.set_session_mute(pid, bool(muted))
    return jsonify(status="ok") if ok else (jsonify(error="pid not found"), 404)


@app.route("/mixer/master", methods=["GET"])
def mixer_get_master():
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    return jsonify(**volume_mixer.get_master())


@app.route("/mixer/master/volume", methods=["POST"])
def mixer_set_master_volume():
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    value = request.get_json(force=True).get("value")
    if value is None:
        return jsonify(error="missing 'value'"), 400
    volume_mixer.set_master_volume(int(value))
    return jsonify(status="ok")


@app.route("/mixer/master/mute", methods=["POST"])
def mixer_set_master_mute():
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    muted = request.get_json(force=True).get("muted")
    if muted is None:
        return jsonify(error="missing 'muted'"), 400
    volume_mixer.set_master_mute(bool(muted))
    return jsonify(status="ok")


# --- Audio output device ---

@app.route("/audio/outputs", methods=["GET"])
def audio_outputs():
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    try:
        return jsonify(outputs=audio_output.list_outputs())
    except RuntimeError as exc:
        return jsonify(error=str(exc)), 500


@app.route("/audio/outputs/<int:index>/select", methods=["POST"])
def audio_select_output(index):
    if not _authorized(request):
        return jsonify(error="unauthorized"), 401
    try:
        audio_output.set_output(index)
        return jsonify(status="ok")
    except RuntimeError as exc:
        return jsonify(error=str(exc)), 500


if __name__ == "__main__":
    app.run(host=config["listen_host"], port=config["listen_port"])
