import json
from pathlib import Path

Import("env")


def as_bool(value):
    if isinstance(value, bool):
        return value
    if isinstance(value, str):
        return value.strip().lower() in ("1", "true", "yes", "on")
    return bool(value)


def as_float(value, default):
    try:
        return float(value)
    except (TypeError, ValueError):
        return default


def as_int(value, default):
    try:
        return int(value)
    except (TypeError, ValueError):
        return default


project_dir = Path(env["PROJECT_DIR"])
config_path = project_dir / "dev.json"

if not config_path.exists():
    print("[dev] dev.json not found; building without development presets")
else:
    with config_path.open("r", encoding="utf-8") as config_file:
        config = json.load(config_file)

    defines = []

    wifi = config.get("wifi", config)
    ssid = str(wifi.get("ssid", "")).strip()
    password = str(wifi.get("password", ""))
    wifi_force = as_bool(wifi.get("force", False))
    if ssid:
        defines.extend([
            ("STACKCHAN_DEFAULT_WIFI_SSID", env.StringifyMacro(ssid)),
            ("STACKCHAN_DEFAULT_WIFI_PASSWORD", env.StringifyMacro(password)),
        ])
        if wifi_force:
            defines.append("STACKCHAN_FORCE_DEFAULT_WIFI")
        force_text = " with forced NVS overwrite" if wifi_force else ""
        print(f"[dev] loaded WiFi preset for SSID '{ssid}'{force_text}")

    llm = config.get("llm", {})
    base_url = str(llm.get("base_url", "")).strip()
    api_key = str(llm.get("api_key", "")).strip()
    model = str(llm.get("model", "")).strip()
    chat_path = str(llm.get("chat_path", "/v1/chat/completions")).strip() or "/v1/chat/completions"
    system_prompt = str(llm.get("system_prompt", "")).strip()
    thinking = str(llm.get("thinking", "")).strip().lower()
    temperature = as_float(llm.get("temperature", 0.7), 0.7)
    max_tokens = as_int(llm.get("max_tokens", 256), 256)
    tls_verify = as_bool(llm.get("tls_verify", False))
    llm_force = as_bool(llm.get("force", False))

    if base_url and model:
        defines.extend([
            ("STACKCHAN_DEFAULT_LLM_BASE_URL", env.StringifyMacro(base_url)),
            ("STACKCHAN_DEFAULT_LLM_CHAT_PATH", env.StringifyMacro(chat_path)),
            ("STACKCHAN_DEFAULT_LLM_API_KEY", env.StringifyMacro(api_key)),
            ("STACKCHAN_DEFAULT_LLM_MODEL", env.StringifyMacro(model)),
            ("STACKCHAN_DEFAULT_LLM_SYSTEM_PROMPT", env.StringifyMacro(system_prompt)),
            ("STACKCHAN_DEFAULT_LLM_THINKING_TYPE", env.StringifyMacro(thinking)),
            ("STACKCHAN_DEFAULT_LLM_TEMPERATURE", temperature),
            ("STACKCHAN_DEFAULT_LLM_MAX_TOKENS", max_tokens),
            ("STACKCHAN_DEFAULT_LLM_TLS_VERIFY", 1 if tls_verify else 0),
        ])
        if llm_force:
            defines.append("STACKCHAN_FORCE_DEFAULT_LLM")
        force_text = " with forced NVS overwrite" if llm_force else ""
        key_text = "with API key" if api_key else "without API key"
        print(f"[dev] loaded LLM preset for model '{model}' at '{base_url}{chat_path}' {key_text}{force_text}")

    tts = config.get("tts", {})
    tts_provider = str(tts.get("provider", "")).strip().lower()
    tts_fallback = as_bool(tts.get("fallback_enabled", True))
    tencent_app_id = str(tts.get("tencent_app_id", "")).strip()
    tencent_secret_id = str(tts.get("tencent_secret_id", "")).strip()
    tencent_secret_key = str(tts.get("tencent_secret_key", "")).strip()
    tencent_voice_type = str(tts.get("tencent_voice_type", "101026")).strip() or "101026"
    tencent_speed = as_float(tts.get("tencent_speed", 0), 0)
    tencent_volume = as_float(tts.get("tencent_volume", 0), 0)
    tts_force = as_bool(tts.get("force", False))

    if tts_provider:
        defines.extend([
            ("STACKCHAN_DEFAULT_TTS_PROVIDER", env.StringifyMacro(tts_provider)),
            ("STACKCHAN_DEFAULT_TTS_FALLBACK_ENABLED", 1 if tts_fallback else 0),
            ("STACKCHAN_DEFAULT_TTS_TENCENT_APP_ID", env.StringifyMacro(tencent_app_id)),
            ("STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_ID", env.StringifyMacro(tencent_secret_id)),
            ("STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_KEY", env.StringifyMacro(tencent_secret_key)),
            ("STACKCHAN_DEFAULT_TTS_TENCENT_VOICE_TYPE", env.StringifyMacro(tencent_voice_type)),
            ("STACKCHAN_DEFAULT_TTS_TENCENT_SPEED", tencent_speed),
            ("STACKCHAN_DEFAULT_TTS_TENCENT_VOLUME", tencent_volume),
        ])
        if tts_force:
            defines.append("STACKCHAN_FORCE_DEFAULT_TTS")
        force_text = " with forced NVS overwrite" if tts_force else ""
        fallback_text = "fallback enabled" if tts_fallback else "fallback disabled"
        print(f"[dev] loaded TTS preset for provider '{tts_provider}' ({fallback_text}){force_text}")

    if defines:
        env.Append(CPPDEFINES=defines)
