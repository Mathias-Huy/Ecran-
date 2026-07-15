"""Windows default audio output (playback device) selection.

pycaw doesn't expose default-device switching (it's an undocumented COM
interface, IPolicyConfig, whose exact shape has changed across Windows
versions - too fragile to hand-roll here). Instead this shells out to the
well-established AudioDeviceCmdlets PowerShell module, which wraps that
same interface reliably.

One-time setup on the PC (PowerShell, no admin required):
    Install-Module -Name AudioDeviceCmdlets -Force -Scope CurrentUser
"""
import json
import subprocess


def _run_ps(command: str) -> str:
    result = subprocess.run(
        ["powershell", "-NoProfile", "-Command", command],
        capture_output=True, text=True, timeout=10,
    )
    if result.returncode != 0:
        raise RuntimeError(
            result.stderr.strip() or
            "Commande PowerShell echouee - AudioDeviceCmdlets est-il installe ? "
            "(Install-Module -Name AudioDeviceCmdlets -Force -Scope CurrentUser)"
        )
    return result.stdout


def list_outputs():
    out = _run_ps(
        "Get-AudioDevice -List | Where-Object {$_.Type -eq 'Playback'} | ConvertTo-Json -Compress"
    )
    devices = json.loads(out) if out.strip() else []
    if isinstance(devices, dict):
        devices = [devices]
    return [
        {"index": d["Index"], "name": d["Name"], "is_default": bool(d["Default"])}
        for d in devices
    ]


def set_output(index: int):
    _run_ps(f"Set-AudioDevice -Index {int(index)}")
