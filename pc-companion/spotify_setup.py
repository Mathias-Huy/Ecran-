"""Run this once, interactively, to authorize Spotify (opens a browser).

Populates .cache-spotify next to this script so companion.py can run
headless (e.g. as a startup service) afterwards without ever needing a
browser again - spotipy refreshes the token on its own from the cache.
"""
import json
import webbrowser
from pathlib import Path

import spotipy
from spotipy.oauth2 import SpotifyOAuth

from spotify_control import CACHE_PATH, SCOPE

CONFIG_PATH = Path(__file__).parent / "config.json"

if not CONFIG_PATH.exists():
    raise SystemExit("config.json manquant. Copie config.example.json vers config.json et remplis 'spotify' d'abord.")

config = json.loads(CONFIG_PATH.read_text())

auth_manager = SpotifyOAuth(
    client_id=config["spotify"]["client_id"],
    client_secret=config["spotify"]["client_secret"],
    redirect_uri=config["spotify"]["redirect_uri"],
    scope=SCOPE,
    cache_path=CACHE_PATH,
    open_browser=True,
)

sp = spotipy.Spotify(auth_manager=auth_manager)
me = sp.me()
print(f"Autorise avec succes pour {me['display_name']} ({me['id']}).")
print(f"Token mis en cache dans {CACHE_PATH} - companion.py peut maintenant tourner sans navigateur.")
