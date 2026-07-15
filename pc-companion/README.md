# PC companion (Discord, Spotify, mélangeur de volume)

Petite app Windows qui reçoit des requêtes HTTP de l'écran et pilote trois
choses en local :
- **Discord** : simule les raccourcis clavier globaux configurés dans
  Discord (mute/deafen/déconnexion). Discord ne permet pas de piloter ces
  actions par API sans validation officielle de l'app — le raccourci
  clavier global est l'alternative fiable pour un projet perso.
- **Spotify** : via l'API Web officielle (lecture en cours, play/pause/
  suivant/précédent). Nécessite un compte **Premium**.
- **Mélangeur de volume Windows** : via `pycaw`, volume/mute par
  application qui émet du son.

## Installation

```
cd pc-companion
python -m venv venv
venv\Scripts\activate
pip install -r requirements.txt
copy config.example.json config.json
```

Édite `config.json` :
- `shared_token` : une chaîne secrète que tu retrouveras à saisir dans le
  portail de configuration de l'écran (voir SETUP.md).
- `hotkeys` : doivent correspondre **exactement** aux raccourcis globaux
  définis dans Discord (voir plus bas).
- `spotify.client_id` / `client_secret` : voir section Spotify plus bas.
  Laisse `client_id` vide si tu ne veux pas cet onglet — l'app tourne sans.

## Configurer les raccourcis dans Discord

Discord → Paramètres utilisateur → Raccourcis clavier (Keybinds) → onglet
Appels vocaux :
1. Assigne un raccourci **global** (pas juste "dans l'app") à "Activer/couper
   le micro" (Toggle Mute), un à "Sourdine" (Toggle Deafen), un à
   "Déconnexion" (Disconnect / Leave Call).
2. Choisis des combinaisons qui ne sont utilisées par aucune autre app
   (évite Ctrl+Shift+M si une autre app l'utilise déjà, par ex Teams).
3. Reporte ces mêmes combinaisons dans `config.json` (`hotkeys.mute`,
   `hotkeys.deafen`, `hotkeys.disconnect`), au format de la lib `keyboard`
   Python (ex: `"ctrl+shift+m"`).

## Configurer Spotify

1. Crée une app sur https://developer.spotify.com/dashboard (gratuit).
2. Dans les paramètres de l'app, ajoute exactement cette Redirect URI :
   `http://127.0.0.1:8888/callback` (ou change-la dans `config.json` si tu
   utilises un autre port/chemin, mais elle doit être identique aux deux
   endroits).
3. Copie `Client ID` et `Client Secret` dans `config.json` (`spotify.client_id`,
   `spotify.client_secret`).
4. Lance **une fois**, de façon interactive (pas au démarrage de Windows) :
   ```
   python spotify_setup.py
   ```
   Un navigateur s'ouvre, autorise l'app avec ton compte Spotify. Le token
   est mis en cache dans `.cache-spotify` — `companion.py` peut ensuite
   tourner en headless (ex: au démarrage de Windows) sans re-demander.

Le contrôle de lecture ne fonctionne que s'il y a déjà une lecture Spotify
active sur un appareil (PC, téléphone...) — l'API distante ne "lance" pas
de son sur un appareil éteint/fermé.

## Le mélangeur de volume ne demande aucune config

`pycaw` (inclus dans `requirements.txt`) parle directement à l'API audio
de Windows — pas de compte, pas de clé.

## Sélection de la sortie audio

Changer le périphérique de lecture par défaut (haut-parleurs/casque/etc.)
passe par le module PowerShell `AudioDeviceCmdlets` (l'API Windows pour ça
est une interface COM non documentée, trop fragile à réimplémenter ici).
Installe-le une fois, dans PowerShell, pas besoin d'admin :

```
Install-Module -Name AudioDeviceCmdlets -Force -Scope CurrentUser
```

Sans ce module, l'onglet Volume affichera "Sortie audio indisponible" mais
le reste (volume par appli, Discord, Spotify) continue de fonctionner
normalement.

## Lancer

**Important : lance un terminal en Administrateur**, sinon la lib `keyboard`
ne peut pas envoyer les touches globalement sous Windows.

```
python companion.py
```

L'app écoute sur `0.0.0.0:5005` (configurable). Vérifie que le pare-feu
Windows autorise les connexions entrantes sur ce port depuis ton réseau
local (une popup Windows Defender apparaît normalement au premier lancement
— autorise "Réseaux privés").

## Test rapide

```
curl -X POST http://localhost:5005/discord/mute -H "Authorization: Bearer <ton-token>"
curl http://localhost:5005/spotify/now-playing -H "Authorization: Bearer <ton-token>"
curl http://localhost:5005/mixer/sessions -H "Authorization: Bearer <ton-token>"
curl http://localhost:5005/audio/outputs -H "Authorization: Bearer <ton-token>"
```

## Démarrage automatique (optionnel)

Pour que `companion.py` tourne dès que Windows démarre : crée un raccourci
vers un `.bat` qui active le venv et lance le script, place-le dans le
dossier `shell:startup`, et configure-le pour "Exécuter en tant
qu'administrateur" (clic droit > Propriétés > Avancé). Assure-toi d'avoir
déjà lancé `spotify_setup.py` au moins une fois avant, sinon l'onglet
Spotify restera en erreur (pas de navigateur disponible au démarrage
automatique).
