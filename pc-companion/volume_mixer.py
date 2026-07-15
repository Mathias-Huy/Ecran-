"""Windows per-app volume mixer, via pycaw (wraps the Core Audio APIs)."""
from ctypes import POINTER, cast

from comtypes import CLSCTX_ALL
from pycaw.pycaw import AudioUtilities, IAudioEndpointVolume, ISimpleAudioVolume


def _master_endpoint():
    devices = AudioUtilities.GetSpeakers()
    interface = devices.Activate(IAudioEndpointVolume._iid_, CLSCTX_ALL, None)
    return cast(interface, POINTER(IAudioEndpointVolume))


def list_sessions():
    sessions = []
    for session in AudioUtilities.GetAllSessions():
        if session.Process is None:
            continue
        volume = session._ctl.QueryInterface(ISimpleAudioVolume)
        sessions.append({
            "pid": session.Process.pid,
            "name": session.Process.name().removesuffix(".exe"),
            "volume": round(volume.GetMasterVolume() * 100),
            "muted": bool(volume.GetMute()),
        })
    return sessions


def _session_volume_by_pid(pid: int):
    for session in AudioUtilities.GetAllSessions():
        if session.Process is not None and session.Process.pid == pid:
            return session._ctl.QueryInterface(ISimpleAudioVolume)
    return None


def set_session_volume(pid: int, value: int) -> bool:
    volume = _session_volume_by_pid(pid)
    if volume is None:
        return False
    volume.SetMasterVolume(max(0, min(100, value)) / 100.0, None)
    return True


def set_session_mute(pid: int, muted: bool) -> bool:
    volume = _session_volume_by_pid(pid)
    if volume is None:
        return False
    volume.SetMute(1 if muted else 0, None)
    return True


def get_master():
    endpoint = _master_endpoint()
    return {
        "volume": round(endpoint.GetMasterVolumeLevelScalar() * 100),
        "muted": bool(endpoint.GetMute()),
    }


def set_master_volume(value: int):
    _master_endpoint().SetMasterVolumeLevelScalar(max(0, min(100, value)) / 100.0, None)


def set_master_mute(muted: bool):
    _master_endpoint().SetMute(1 if muted else 0, None)
