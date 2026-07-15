# Ecran — dashboard Waveshare ESP32-S3-Touch-LCD-7

Dashboard tactile pour piloter des lumières Philips Hue, contrôler Discord
(mute/deafen/déconnexion), afficher/contrôler Spotify et gérer le
mélangeur de volume Windows, depuis un écran
[Waveshare ESP32-S3-Touch-LCD-7](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-7)
(800×480, tactile GT911).

## Architecture

```
┌──────────────────────────┐      HTTP (LAN)      ┌────────────────────┐
│  ESP32-S3-Touch-LCD-7     │ ───────────────────► │  Pont Hue local     │
│  (firmware/, LVGL UI)     │                       └────────────────────┘
│  onglets: Lumieres,       │      HTTP (LAN)      ┌────────────────────┐
│  Discord, Spotify, Volume │ ───────────────────► │  PC companion       │
│                           │                       │  (pc-companion/)    │
│  barre de statut: WiFi /  │                       │  → Discord (touches │
│  Hue / companion          │                       │    clavier globales)│
└──────────────────────────┘                       │  → Spotify Web API  │
                                                     │  → pycaw (mixeur    │
                                                     │    Windows)         │
                                                     └────────────────────┘
```

- `firmware/` — projet PlatformIO (Arduino) : UI LVGL, clients HTTP vers
  le pont Hue et l'app companion. Aucun secret compilé en dur : le WiFi et
  toute la config (IP/clés Hue, IP/token companion) se règlent depuis
  l'écran au premier démarrage via un portail captif (WiFiManager),
  stockés en NVS.
- `pc-companion/` — app Python Windows : reçoit les requêtes de l'écran et
  pilote Discord (raccourcis clavier globaux — pas d'API officielle
  disponible pour un projet non validé par Discord), Spotify (API Web
  officielle) et le mélangeur de volume Windows (`pycaw`).
- `tools/hue_pair.py` — helper pour générer la clé API du pont Hue.
- `tools/img_to_lvgl.py` — convertit un PNG (ou un glyph intégré) en
  bitmap LVGL pour ajouter des icônes custom.

## Démarrage rapide

Voir [SETUP.md](./SETUP.md) pour l'installation complète.
