# Guide d'installation

Quatre pièces à mettre en place : le firmware de l'écran, l'app companion
sur ton PC (Discord + Spotify + mélangeur de volume), le pont Hue, et enfin
la configuration réseau (tout se fait depuis l'écran, pas de recompilation
nécessaire pour changer d'IP ou de clés).

## 0. Prérequis

- [PlatformIO](https://platformio.org/) (extension VS Code ou CLI)
- Python 3.9+ sur le PC Windows
- Le pont Hue et l'écran sur le **même réseau local** que le PC
- Un compte Spotify **Premium** si tu veux l'onglet Spotify (l'API de
  contrôle de lecture est réservée aux comptes Premium)

## 1. App companion (PC Windows)

Suis `pc-companion/README.md` en détail. En résumé :

```
cd pc-companion
python -m venv venv
venv\Scripts\activate
pip install -r requirements.txt
copy config.example.json config.json
```

- Remplis `shared_token` et `hotkeys` (voir la section Discord du README
  companion pour configurer les raccourcis globaux).
- Pour Spotify : crée une app sur https://developer.spotify.com/dashboard,
  remplis `spotify.client_id`/`client_secret` dans `config.json`, puis lance
  une fois `python spotify_setup.py` (ouvre un navigateur pour autoriser).
- Le mélangeur de volume (`pycaw`) ne demande aucune config supplémentaire.

Lance ensuite (en **Administrateur**, requis pour les raccourcis clavier
globaux) :

```
python companion.py
```

Note l'IP locale du PC (`ipconfig`) et le port (5005 par défaut) — tu en
auras besoin à l'étape 3.

## 2. Firmware (écran)

### 2.1 Récupérer le port LVGL officiel

La lib `ESP32_Display_Panel` (Espressif) gère l'init bas niveau de l'écran
(RGB, GT911, CH422G). Son exemple `examples/platformio/lvgl_v8_port/`
fournit les fichiers `lvgl_port_v8.h` / `lvgl_port_v8.cpp` qui font le pont
avec LVGL — copie-les tels quels dans `firmware/src/` :

```
git clone --depth 1 https://github.com/esp-arduino-libs/ESP32_Display_Panel /tmp/edp
cp /tmp/edp/examples/platformio/lvgl_v8_port/lvgl_port_v8.* firmware/src/
```

Ce sont des fichiers vendor, à ne pas modifier — le reste du firmware
(WiFi, Hue, Discord, Spotify, mixer, UI) est dans
`firmware/src/{net,ui}/` et `main.cpp`.

> Le macro `ESP_PANEL_BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_7` dans
> `platformio.ini` peut différer légèrement selon la version de la lib
> installée. Si PlatformIO se plaint d'un macro inconnu au premier build,
> regarde `.pio/libdeps/*/ESP32_Display_Panel/src/board/ESP_Panel_Board_Supported.h`
> pour le nom exact et corrige `build_flags`.

### 2.2 Build & flash

Pas de secrets à copier ici : toute la config (WiFi, pont Hue, companion)
se fait depuis l'écran au premier démarrage (étape 3).

```
cd firmware
pio run -t upload
pio device monitor
```

## 3. Premier démarrage - configuration depuis l'écran

Au tout premier boot (ou après avoir appuyé sur le bouton ⚙ de la barre
de statut), l'écran ouvre un point d'accès WiFi **"EcranDashboard-Setup"**
avec un portail captif :

1. Connecte ton téléphone/PC à ce réseau WiFi.
2. Une page de configuration s'ouvre automatiquement (sinon va sur
   `192.168.4.1`).
3. Renseigne : ton WiFi habituel (SSID/mot de passe), l'IP du pont Hue,
   la clé API Hue, l'IP/port/token de l'app companion.
4. Valide - l'écran redémarre et se connecte à ton réseau.

Pour l'IP et la clé API du pont Hue, génère-les avant avec :

```
python tools/hue_pair.py
```

(appuie sur le bouton physique du pont quand demandé).

## 4. Vérification

La barre en haut de l'écran affiche trois pastilles (WiFi / Hue / PC) :
vertes si joignables, rouges sinon. Si une pastille reste rouge, revérifie
l'IP/clé correspondante en rappuyant sur ⚙ pour rouvrir le portail de
configuration.

- Onglet **Lumières** : vide + message d'erreur si le pont Hue est
  injoignable.
- Onglet **Discord** : "Echec" sur un bouton si l'app companion est
  injoignable (vérifie IP/port/token, pare-feu Windows).
- Onglet **Spotify** : "Rien en cours de lecture" tant qu'aucune lecture
  active n'existe sur un appareil Spotify (ouvre l'app Spotify sur ton PC
  ou ton téléphone et lance un morceau).
- Onglet **Volume** : liste les applications qui émettent du son sur le
  PC ; vide si aucune ne joue de son actuellement.
