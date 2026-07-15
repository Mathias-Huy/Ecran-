"""One-off helper to pair with a Philips Hue bridge and print an API key.

Usage:
    python tools/hue_pair.py [bridge_ip]

If bridge_ip is omitted, tries Hue's public discovery endpoint to find it
on your local network. No third-party dependencies (stdlib only).
"""
import json
import sys
import time
import urllib.error
import urllib.request


def discover_bridge_ip() -> str:
    with urllib.request.urlopen("https://discovery.meethue.com/", timeout=10) as resp:
        bridges = json.loads(resp.read())
    if not bridges:
        raise SystemExit(
            "Aucun pont Hue trouve automatiquement. Relance avec l'IP en argument: "
            "python tools/hue_pair.py 192.168.1.xx"
        )
    return bridges[0]["internalipaddress"]


def request_api_key(bridge_ip: str) -> str:
    url = f"http://{bridge_ip}/api"
    body = json.dumps({"devicetype": "ecran_dashboard#esp32"}).encode()
    req = urllib.request.Request(url, data=body, method="POST")
    with urllib.request.urlopen(req, timeout=5) as resp:
        result = json.loads(resp.read())

    entry = result[0]
    if "success" in entry:
        return entry["success"]["username"]
    if "error" in entry and entry["error"]["type"] == 101:
        raise LinkButtonNotPressed()
    raise SystemExit(f"Erreur inattendue du pont Hue: {entry}")


class LinkButtonNotPressed(Exception):
    pass


def main():
    bridge_ip = sys.argv[1] if len(sys.argv) > 1 else discover_bridge_ip()
    print(f"Pont Hue: {bridge_ip}")
    print("Appuie sur le bouton physique du pont Hue maintenant, puis attends...")

    for attempt in range(30):
        try:
            username = request_api_key(bridge_ip)
            print("\nSucces ! Ajoute ceci dans firmware/include/secrets.h :\n")
            print(f'#define HUE_BRIDGE_IP  "{bridge_ip}"')
            print(f'#define HUE_API_KEY    "{username}"')
            return
        except LinkButtonNotPressed:
            time.sleep(1)

    raise SystemExit("Bouton non presse a temps, relance le script.")


if __name__ == "__main__":
    main()
