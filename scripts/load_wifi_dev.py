import json
from pathlib import Path

Import("env")


def as_bool(value):
    if isinstance(value, bool):
        return value
    if isinstance(value, str):
        return value.strip().lower() in ("1", "true", "yes", "on")
    return bool(value)


project_dir = Path(env["PROJECT_DIR"])
config_path = project_dir / "wifi.dev.json"

if config_path.exists():
    with config_path.open("r", encoding="utf-8") as config_file:
        config = json.load(config_file)

    ssid = str(config.get("ssid", "")).strip()
    password = str(config.get("password", ""))
    force = as_bool(config.get("force", False))

    if ssid:
        defines = [
            ("STACKCHAN_DEFAULT_WIFI_SSID", env.StringifyMacro(ssid)),
            ("STACKCHAN_DEFAULT_WIFI_PASSWORD", env.StringifyMacro(password)),
        ]
        if force:
            defines.append("STACKCHAN_FORCE_DEFAULT_WIFI")

        env.Append(CPPDEFINES=defines)
        force_text = " with forced NVS overwrite" if force else ""
        print(f"[wifi-dev] loaded WiFi preset from wifi.dev.json for SSID '{ssid}'{force_text}")
    else:
        print("[wifi-dev] wifi.dev.json exists but ssid is empty; WiFi preset disabled")
else:
    print("[wifi-dev] wifi.dev.json not found; building without WiFi preset")
