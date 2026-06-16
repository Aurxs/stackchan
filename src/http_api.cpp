#include "http_api.h"

#include <ArduinoJson.h>

namespace {
constexpr size_t kMaxJsonBodyBytes = 4096;

struct NamedLedColor {
    const char* name;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

constexpr NamedLedColor kNamedLedColors[] = {
    {"red", 0xff, 0x00, 0x00},
    {"pink", 0xff, 0x4f, 0xa3},
    {"orange", 0xff, 0x88, 0x00},
    {"yellow", 0xff, 0xd4, 0x00},
    {"green", 0x00, 0xcc, 0x66},
    {"cyan", 0x00, 0xd5, 0xff},
    {"blue", 0x00, 0x66, 0xff},
    {"purple", 0x8a, 0x2b, 0xe2},
    {"white", 0xff, 0xff, 0xff},
    {"warm_white", 0xff, 0xd8, 0xa8},
};

const char kRootPage[] PROGMEM = R"STACKCHAN_HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>StackChan Console</title>
<style>
:root{color-scheme:light;--bg:#f4f7fb;--panel:#fff;--panel-2:#eef3f8;--ink:#17202a;--muted:#697586;--line:#dce4ee;--brand:#0b74de;--brand-dark:#075fb8;--ok:#12945f;--warn:#b76a00;--danger:#c2413a;--shadow:0 18px 50px rgba(20,40,70,.12)}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(135deg,#f7fafc 0%,#eaf1f8 48%,#f6f3ec 100%);color:var(--ink);font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Arial,sans-serif}
button,input,textarea,select{font:inherit}
.app{display:grid;grid-template-columns:320px minmax(0,1fr);min-height:100vh}
.side{padding:22px;background:#101722;color:#edf4fb;display:flex;flex-direction:column;gap:20px}
.brand{display:flex;align-items:center;gap:12px}
.mark{width:42px;height:42px;border-radius:12px;background:linear-gradient(145deg,#2ba5ff,#20c997);display:grid;place-items:center;font-weight:800;color:#07111e}
.brand h1{font-size:18px;line-height:1.1;margin:0}
.brand p{margin:4px 0 0;color:#aebdca;font-size:13px}
.connect{background:rgba(255,255,255,.08);border:1px solid rgba(255,255,255,.1);border-radius:8px;padding:14px}
.connect label,.field label{display:block;margin:0 0 7px;color:#6c7887;font-size:13px;font-weight:650}
.side .connect label{color:#b9c7d4}
.row{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:8px}
input,textarea,select{width:100%;min-width:0;border:1px solid var(--line);border-radius:7px;background:#fff;color:var(--ink);padding:10px 11px;outline:none}
textarea{resize:vertical;min-height:106px;line-height:1.45}
input:focus,textarea:focus,select:focus{border-color:var(--brand);box-shadow:0 0 0 3px rgba(11,116,222,.14)}
.side input{background:#0c121c;border-color:#2a3544;color:#fff}
.side input:focus{box-shadow:0 0 0 3px rgba(32,201,151,.16)}
.btn{border:0;border-radius:7px;background:var(--brand);color:#fff;padding:10px 13px;font-weight:750;cursor:pointer;white-space:nowrap}
.btn:hover{background:var(--brand-dark)}
.btn.secondary{background:#e8eef5;color:#15202b}
.btn.secondary:hover{background:#dce6f1}
.btn.danger{background:var(--danger)}
.btn.danger:hover{background:#a73530}
.btn.ghost{background:transparent;color:#d8e4ef;border:1px solid #344256}
.btn.ghost:hover{background:#1a2533}
.nav{display:grid;gap:6px}
.nav button{border:0;border-radius:7px;background:transparent;color:#cbd7e3;text-align:left;padding:11px 12px;cursor:pointer}
.nav button:hover,.nav button.active{background:#1d2a3a;color:#fff}
.sideFoot{margin-top:auto;color:#91a1b2;font-size:12px;line-height:1.45}
.main{padding:28px}
.top{display:flex;align-items:flex-start;justify-content:space-between;gap:20px;margin-bottom:24px}
.top h2{font-size:27px;margin:0 0 7px}
.top p{margin:0;color:var(--muted)}
.statusPill{display:inline-flex;align-items:center;gap:8px;border:1px solid var(--line);background:rgba(255,255,255,.72);border-radius:999px;padding:8px 12px;font-size:13px;color:var(--muted)}
.dot{width:9px;height:9px;border-radius:99px;background:#9aa7b4}
.dot.ok{background:var(--ok)}
.dot.warn{background:var(--warn)}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,260px),1fr));gap:16px}
.card{min-width:0;background:rgba(255,255,255,.9);border:1px solid rgba(220,228,238,.9);border-radius:8px;box-shadow:var(--shadow);padding:18px}
.card.wide{grid-column:span 2}
.card.full{grid-column:1/-1}
.card h3{font-size:15px;margin:0 0 14px}
.metric{display:grid;grid-template-columns:1fr auto;gap:9px;padding:10px 0;border-top:1px solid #edf1f5}
.metric:first-of-type{border-top:0;padding-top:0}
.metric span{color:var(--muted)}
.metric b{font-weight:750;text-align:right}
.apiItem{border-top:1px solid #edf1f5}
.apiItem:first-of-type{border-top:0}
.apiItem summary{display:grid;grid-template-columns:1fr auto;gap:9px;padding:10px 0;cursor:pointer;list-style:none}
.apiItem summary::-webkit-details-marker{display:none}
.apiItem summary span{color:var(--muted)}
.apiItem summary b{font-weight:750;text-align:right}
.apiItem summary span:before{content:"+";display:inline-block;width:18px;color:var(--brand);font-weight:850}
.apiItem[open] summary span:before{content:"-"}
.apiParams{display:grid;gap:8px;padding:0 0 12px 18px;color:var(--muted);font-size:13px}
.apiParams code{color:#192532;background:#eef3f8;border:1px solid var(--line);border-radius:5px;padding:2px 5px;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:12px}
.apiParams .metric{padding:7px 0;grid-template-columns:minmax(0,130px) minmax(0,1fr)}
.apiParams .metric b{text-align:left;font-weight:650}
.actions{display:flex;flex-wrap:wrap;gap:9px}
.action{border:1px solid var(--line);border-radius:7px;background:#fff;color:#192532;padding:10px 12px;cursor:pointer}
.action:hover{border-color:#aebdca;background:#f8fafc}
.action.primary{background:#122033;color:#fff;border-color:#122033}
.stack{display:grid;gap:14px}
.range{display:grid;grid-template-columns:62px 1fr 52px;gap:12px;align-items:center}
.range label{color:var(--muted);font-size:13px}
.range output{text-align:right;font-weight:750}
input[type=range]{padding:0;border:0;box-shadow:none;accent-color:var(--brand)}
.motorPanel{display:grid;grid-template-columns:minmax(220px,300px) minmax(0,1fr);gap:30px;align-items:center}
.motorPad{position:relative;width:min(100%,300px);aspect-ratio:1;margin:auto;border-radius:50%;background:#fff;border:1px solid #d7e2ee;box-shadow:0 18px 36px rgba(35,58,84,.09);touch-action:manipulation;isolation:isolate;overflow:hidden}
.motorPad:before{content:"";position:absolute;inset:27%;border-radius:50%;background:#eef4f9;border:1px solid #d8e4f0;z-index:0}
.padBtn{position:absolute;border:0;background:transparent;color:#142233;font-weight:850;font-size:23px;cursor:pointer;display:grid;place-items:center;z-index:2}
.padBtn:hover,.padBtn:focus-visible{background:radial-gradient(circle at center,rgba(11,116,222,.08) 0 34px,transparent 35px);outline:none}
.padBtn:active{background:radial-gradient(circle at center,rgba(11,116,222,.14) 0 34px,transparent 35px)}
.padBtn.up{left:30%;top:0;width:40%;height:27%;border-radius:999px 999px 18px 18px}
.padBtn.right{right:0;top:30%;width:27%;height:40%;border-radius:18px 999px 999px 18px}
.padBtn.down{left:30%;bottom:0;width:40%;height:27%;border-radius:18px 18px 999px 999px}
.padBtn.left{left:0;top:30%;width:27%;height:40%;border-radius:999px 18px 18px 999px}
.padHome{position:absolute;left:50%;top:50%;width:68px;height:68px;transform:translate(-50%,-50%);border:1px solid #d2deeb;border-radius:50%;background:#fff;color:#18b95d;z-index:4;display:grid;place-items:center;cursor:pointer;box-shadow:0 7px 18px rgba(28,48,70,.11)}
.padHome:hover,.padHome:focus-visible{background:#f8fbff;outline:none}
.padHome svg{width:36px;height:36px;stroke:currentColor;fill:none;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.padHint{display:none}
.padHint.h1{right:32%;top:36%;transform:rotate(45deg)}
.padHint.h10{right:18%;top:22%;transform:rotate(45deg)}
.padHint.n1{left:32%;bottom:36%;transform:rotate(45deg)}
.padHint.n10{left:18%;bottom:22%;transform:rotate(45deg)}
.motorReadout{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;border-bottom:1px solid #edf1f5;padding-bottom:14px}
.motorReadout .metric{border-top:0;padding:0;grid-template-columns:auto 1fr;align-items:baseline}
.motorReadout .metric b{text-align:right}
.segmented{display:flex;gap:8px}
.segmented .action{flex:1}
.segmented .action.active{background:#122033;color:#fff;border-color:#122033}
.motorNote{margin:0}
.check{display:flex;align-items:center;gap:9px;color:var(--muted);font-size:13px}
.check input{width:auto;min-width:0;accent-color:var(--brand);box-shadow:none}
.switch{display:flex;align-items:center;gap:10px;align-self:end;padding-bottom:8px;color:#142233;font-weight:750;cursor:pointer}
.switch input{position:absolute;opacity:0;pointer-events:none}
.switch span{width:50px;height:28px;border-radius:999px;background:#d8e2ed;border:1px solid #c7d4e2;position:relative;transition:.18s ease}
.switch span:before{content:"";position:absolute;left:3px;top:3px;width:20px;height:20px;border-radius:50%;background:#fff;box-shadow:0 2px 8px rgba(20,35,55,.22);transition:.18s ease}
.switch input:checked+span{background:var(--brand);border-color:var(--brand)}
.switch input:checked+span:before{transform:translateX(22px)}
.switch input:focus-visible+span{box-shadow:0 0 0 3px rgba(11,116,222,.18)}
.miniGrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.ledPanel{display:grid;grid-template-columns:minmax(280px,420px) minmax(300px,1fr);gap:28px;align-items:start}
.ledControls{display:grid;gap:14px}
.ledPreviewPanel{display:grid;gap:18px;border:1px solid var(--line);border-radius:8px;padding:16px;background:#fff}
.ledStripRow{display:grid;gap:9px}
.ledStripMeta{display:flex;align-items:center;justify-content:space-between;gap:12px;color:#6c7887;font-size:13px;font-weight:650}
.ledStripBar{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:6px}
.ledDot{height:36px;border:1px solid #ccd8e5;border-radius:7px;background:#000;box-shadow:inset 0 0 0 3px rgba(255,255,255,.45)}
.ledBox{display:grid;gap:12px;border:1px solid var(--line);border-radius:8px;padding:13px;background:#fff}
.ledHead{display:flex;justify-content:space-between;align-items:center;gap:12px}
.ledHead h4{margin:0;font-size:14px}
.ledPreview{width:34px;height:34px;border-radius:50%;border:1px solid #ccd8e5;background:#000;box-shadow:inset 0 0 0 4px rgba(255,255,255,.55)}
input[type=color]{height:42px;padding:3px;cursor:pointer}
.panel{display:none}
.panel.active{display:block}
.log{height:230px;overflow:auto;border:1px solid var(--line);background:#0d1420;color:#dbe8f5;border-radius:8px;padding:12px;font:12px/1.5 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;white-space:pre-wrap}
.json{height:320px}
.muted{color:var(--muted);font-size:13px}
.notice{border-left:4px solid var(--brand);background:#edf6ff;padding:12px 14px;border-radius:6px;color:#1d4e7d;font-size:13px}
.configBlock{display:grid;gap:13px;border:1px solid var(--line);border-radius:8px;padding:14px;background:#f8fafc}
.configBlock h4{margin:0;font-size:14px}
.configBlock[hidden],.field[hidden]{display:none}
.readonly{background:#eef3f8;color:#4f5f70}
.chatTranscript{min-height:180px;max-height:320px;overflow:auto;border:1px solid var(--line);background:#f8fafc;border-radius:8px;padding:12px;line-height:1.55;white-space:pre-wrap}
.chatTranscript:empty:before{content:"No chat output yet.";color:var(--muted)}
@media (max-width:1100px){.card.wide{grid-column:1/-1}.row{grid-template-columns:1fr}.row .btn{width:100%}}
@media (max-width:900px){.app{grid-template-columns:1fr}.side{position:static}.main{padding:20px}.top{display:block}.statusPill{margin-top:14px}.card,.card.wide{grid-column:1/-1}.nav{grid-template-columns:repeat(2,1fr)}.motorPanel{grid-template-columns:1fr}}
@media (max-width:640px){.ledPanel{grid-template-columns:1fr}.ledStripBar{gap:4px}.ledDot{height:30px}}
</style>
</head>
<body>
<div class="app">
<aside class="side">
<div class="brand"><div class="mark">SC</div><div><h1>StackChan</h1><p>LAN Console</p></div></div>
<div class="connect">
<label for="endpoint">Device endpoint</label>
<input id="endpoint" placeholder="http://stackchan.local">
<p class="sideFoot" id="endpointHint">Use this page from StackChan or enter the device IP.</p>
</div>
<nav class="nav" aria-label="Sections">
<button class="active" data-panel="overview">Overview</button>
<button data-panel="chat">Chat</button>
<button data-panel="test">Test controls</button>
<button data-panel="config">Configuration</button>
<button data-panel="raw">Raw status</button>
</nav>
<div class="sideFoot">API routes: /api/status, /api/chat, /api/llm, /api/face, /api/motor, /api/motion, /api/leds, /api/leds/preset, /api/tts, /api/wifi</div>
</aside>
<main class="main">
<div class="top">
<div><h2 id="pageTitle">Overview</h2><p>Connect, test expressions and motion, then update WiFi settings from one browser page.</p></div>
<div class="statusPill"><span class="dot" id="connDot"></span><span id="connText">Not connected</span></div>
</div>
<section class="panel active" id="overview">
<div class="grid">
<div class="card"><h3>Firmware</h3><div class="metric"><span>Name</span><b id="fwName">-</b></div><div class="metric"><span>Version</span><b id="fwVersion">-</b></div><div class="metric"><span>Uptime</span><b id="uptime">-</b></div></div>
<div class="card"><h3>Network</h3><div class="metric"><span>Mode</span><b id="wifiMode">-</b></div><div class="metric"><span>SSID</span><b id="wifiSsid">-</b></div><div class="metric"><span>IP</span><b id="wifiIp">-</b></div><div class="metric"><span>RSSI</span><b id="wifiRssi">-</b></div></div>
<div class="card"><h3>Current State</h3><div class="metric"><span>Face</span><b id="faceState">-</b></div><div class="metric"><span>Pan</span><b id="panState">-</b></div><div class="metric"><span>Tilt</span><b id="tiltState">-</b></div><div class="metric"><span>Moving</span><b id="movingState">-</b></div><div class="metric"><span>Left LED</span><b id="ledLeftState">-</b></div><div class="metric"><span>Right LED</span><b id="ledRightState">-</b></div></div>
<div class="card"><h3>TTS</h3><div class="metric"><span>State</span><b id="ttsState">-</b></div><div class="metric"><span>Provider</span><b id="ttsProvider">-</b></div><div class="metric"><span>Active</span><b id="ttsActiveProvider">-</b></div><div class="metric"><span>Configured</span><b id="ttsConfigured">-</b></div><div class="metric"><span>Muted</span><b id="ttsMutedState">-</b></div><div class="metric"><span>Fallback</span><b id="ttsFallback">-</b></div><div class="metric"><span>Voice</span><b id="ttsVoice">-</b></div><div class="metric"><span>Error</span><b id="ttsError">-</b></div><div class="metric"><span>Fallback reason</span><b id="ttsFallbackReason">-</b></div></div>
<div class="card"><h3>TTS Queue</h3><div class="metric"><span>Text bytes</span><b id="ttsTextBytes">-</b></div><div class="metric"><span>Text sentences</span><b id="ttsTextSentences">-</b></div><div class="metric"><span>Audio queue</span><b id="ttsAudioQueue">-</b></div><div class="metric"><span>Audio bytes</span><b id="ttsAudioBytes">-</b></div><div class="metric"><span>Spoken</span><b id="ttsSpoken">-</b></div></div>
<div class="card"><h3>LLM</h3><div class="metric"><span>Configured</span><b id="llmConfigured">-</b></div><div class="metric"><span>State</span><b id="llmState">-</b></div><div class="metric"><span>Model</span><b id="llmModel">-</b></div><div class="metric"><span>Error</span><b id="llmError">-</b></div></div>
<div class="card full"><h3>Available APIs</h3>
<details class="apiItem"><summary><span>Status</span><b>GET /api/status</b></summary><div class="apiParams"><div class="metric"><span>Parameters</span><b>None</b></div><div class="metric"><span>Returns</span><b>Firmware, WiFi, face, motor and LED state</b></div></div></details>
<details class="apiItem"><summary><span>Face</span><b>POST /api/face</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"face":"happy"}</code></b></div><div class="metric"><span>face</span><b>neutral, happy, sad, angry, sleepy, surprised</b></div></div></details>
<details class="apiItem"><summary><span>Motor</span><b>POST /api/motor</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"pan":0,"tilt":45,"speed":300}</code></b></div><div class="metric"><span>pan</span><b>Required integer degrees</b></div><div class="metric"><span>tilt</span><b>Required integer degrees, 0-90</b></div><div class="metric"><span>speed</span><b>Optional integer, default motion speed</b></div></div></details>
<details class="apiItem"><summary><span>Motion</span><b>POST /api/motion</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"motion":"nod"}</code></b></div><div class="metric"><span>motion</span><b>nod, shake, center</b></div></div></details>
<details class="apiItem"><summary><span>LED Strips</span><b>GET/POST /api/leds</b></summary><div class="apiParams"><div class="metric"><span>Static</span><b><code>{"strip":"left","color":"red","brightness":96}</code></b></div><div class="metric"><span>Preset</span><b><code>POST /api/leds/preset {"preset":"breath","color":"pink"}</code></b></div><div class="metric"><span>strip</span><b>left, right, all</b></div><div class="metric"><span>color</span><b>named, #RRGGBB, RGB fields; rainbow for sparkle/breath</b></div><div class="metric"><span>speed</span><b>Preset only, cycles per minute</b></div></div></details>
<details class="apiItem"><summary><span>TTS</span><b>POST /api/tts</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"text":"hello","interrupt":true}</code></b></div><div class="metric"><span>Options</span><b>voice, rate, volume, pitch, interrupt</b></div><div class="metric"><span>Config</span><b>GET/POST /api/tts/config</b></div><div class="metric"><span>Mute</span><b>POST /api/tts/mute</b></div><div class="metric"><span>Status</span><b>GET /api/tts</b></div><div class="metric"><span>Stop</span><b>POST /api/tts/stop</b></div></div></details>
<details class="apiItem"><summary><span>LLM Config</span><b>GET/POST /api/llm</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"base_url":"https://api.deepseek.com","chat_path":"/chat/completions","model":"deepseek-v4-flash"}</code></b></div><div class="metric"><span>Options</span><b>api_key, system_prompt, thinking, temperature, max_tokens, tls_verify</b></div></div></details>
<details class="apiItem"><summary><span>Chat</span><b>POST /api/chat</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"message":"hello","speak":true,"interrupt_tts":true}</code></b></div><div class="metric"><span>Status</span><b>GET /api/chat</b></div><div class="metric"><span>Stop</span><b>POST /api/chat/stop</b></div><div class="metric"><span>Returns</span><b>partial_text, text_queue_bytes, audio_queue_size, spoken_count</b></div></div></details>
<details class="apiItem"><summary><span>WiFi</span><b>POST /api/wifi</b></summary><div class="apiParams"><div class="metric"><span>Body</span><b><code>{"ssid":"Network","password":"secret"}</code></b></div><div class="metric"><span>ssid</span><b>Required WiFi network name</b></div><div class="metric"><span>password</span><b>Optional for open networks</b></div><div class="metric"><span>Also accepts</span><b>Form fields ssid and password</b></div></div></details>
</div>
</div>
</section>
<section class="panel" id="chat">
<div class="grid">
<div class="card wide"><h3>Cloud Chat</h3><div class="stack"><div class="field"><label for="chatMessage">Message</label><textarea id="chatMessage" maxlength="2048">你好，请用一句话介绍你自己。</textarea></div><div class="miniGrid"><label class="check"><input id="chatSpeak" type="checkbox" checked>Speak reply</label><label class="check"><input id="chatInterrupt" type="checkbox" checked>Interrupt current audio</label><div class="field"><label for="chatVoice">Voice</label><input id="chatVoice" value="zh-CN-XiaoxiaoNeural" maxlength="120"></div><div class="field"><label for="chatRate">Rate</label><input id="chatRate" value="+0%" maxlength="8"></div></div><div class="actions"><button class="btn" id="chatSendBtn">Send</button><button class="btn danger" id="chatStopBtn">Stop</button><button class="action" id="chatStatusBtn">Chat status</button></div></div></div>
<div class="card wide"><h3>Reply</h3><div class="chatTranscript" id="chatTranscript"></div></div>
<div class="card"><h3>Chat State</h3><div class="metric"><span>State</span><b id="chatState">-</b></div><div class="metric"><span>Text bytes</span><b id="chatTextBytes">-</b></div><div class="metric"><span>Text sentences</span><b id="chatTextSentences">-</b></div><div class="metric"><span>Audio queue</span><b id="chatAudioQueue">-</b></div><div class="metric"><span>Queued</span><b id="chatQueued">-</b></div><div class="metric"><span>Spoken</span><b id="chatSpoken">-</b></div><div class="metric"><span>Error</span><b id="chatError">-</b></div></div>
<div class="card"><h3>Speech Options</h3><div class="stack"><div class="field"><label for="chatVolume">Prosody volume</label><input id="chatVolume" value="+0%" maxlength="8"></div><div class="field"><label for="chatPitch">Pitch</label><input id="chatPitch" value="+0Hz" maxlength="8"></div></div></div>
</div>
</section>
<section class="panel" id="test">
<div class="grid">
<div class="card wide"><h3>Motor</h3><div class="motorPanel"><div class="motorPad" aria-label="Motor direction pad"><button class="padBtn up" data-motor-dx="0" data-motor-dy="1" title="Y">Y</button><button class="padBtn right" data-motor-dx="-1" data-motor-dy="0" title="X">X</button><button class="padBtn down" data-motor-dx="0" data-motor-dy="-1" title="-Y">-Y</button><button class="padBtn left" data-motor-dx="1" data-motor-dy="0" title="-X">-X</button><button class="padHome" id="centerBtn" title="Center"><svg viewBox="0 0 32 32" aria-hidden="true"><path d="M5 15.5 16 6l11 9.5"/><path d="M8.5 14.5V26h6v-7h3v7h6V14.5"/></svg></button></div><div class="stack"><div class="motorReadout"><div class="metric"><span>Pan</span><b id="panOut">0 deg</b></div><div class="metric"><span>Tilt</span><b id="tiltOut">0 deg</b></div></div><div class="field"><label>Step</label><div class="segmented"><button class="action active" data-step="1">1 deg</button><button class="action" data-step="10">10 deg</button></div></div><div class="field"><label for="speed">Speed</label><input id="speed" type="number" min="50" max="600" step="10" value="300"></div><p class="muted motorNote">Tap an axis to move StackChan by the selected step. The home button returns to center.</p></div></div></div>
<div class="card wide"><h3>LED Strips</h3><div class="ledPanel"><div class="ledControls"><div class="miniGrid"><div class="field"><label for="ledTarget">Target</label><select id="ledTarget"><option value="all" selected>all</option><option value="left">left</option><option value="right">right</option></select></div><label class="switch"><input id="ledEnabled" type="checkbox"><span></span><b id="ledPowerText">Off</b></label></div><div class="range"><label for="ledBrightness">Bright</label><input id="ledBrightness" type="range" min="0" max="255" step="1" value="96"><output id="ledBrightnessOut">96</output></div><div class="miniGrid" id="ledColorWrap"><div class="field"><label for="ledColorName">Color</label><select id="ledColorName"><option value="red">red</option><option value="pink">pink</option><option value="orange" selected>orange</option><option value="yellow">yellow</option><option value="green">green</option><option value="cyan">cyan</option><option value="blue">blue</option><option value="purple">purple</option><option value="white">white</option><option value="warm_white">warm_white</option><option value="custom">custom hex</option><option value="rainbow" hidden>rainbow</option></select></div><div class="field"><label for="ledColor">Hex</label><input id="ledColor" type="color" value="#ff8800"></div></div><div class="miniGrid"><div class="field"><label for="ledPreset">Preset</label><select id="ledPreset"><option value="none">none</option><option value="rainbow">rainbow</option><option value="sparkle">sparkle</option><option value="breath">breath</option></select></div><div class="field" id="ledSpeedField" hidden><label for="ledSpeed">Speed</label><input id="ledSpeed" type="number" min="1" max="600" step="1"></div></div><button class="btn" id="ledApplyBtn">Apply</button></div><div class="ledPreviewPanel"><div class="ledStripRow"><div class="ledStripMeta"><span>Left</span><b id="leftLedPreviewText">off</b></div><div class="ledStripBar" id="leftLedBar"><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span></div></div><div class="ledStripRow"><div class="ledStripMeta"><span>Right</span><b id="rightLedPreviewText">off</b></div><div class="ledStripBar" id="rightLedBar"><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span><span class="ledDot"></span></div></div></div></div></div>
<div class="card wide"><h3>Text to Speech</h3><div class="stack"><div class="field"><label for="ttsText">Text</label><textarea id="ttsText" maxlength="2048">你好，我是 StackChan。</textarea></div><div class="miniGrid"><div class="field"><label for="ttsProviderTest">Configured provider</label><input class="readonly" id="ttsProviderTest" disabled value="Not loaded"></div><label class="check"><input id="ttsInterrupt" type="checkbox" checked>Interrupt current speech</label></div><div class="miniGrid"><div class="field" id="ttsEdgeVoiceField"><label for="ttsVoiceInput">Edge voice</label><select id="ttsVoiceInput"><option value="zh-CN-XiaoxiaoNeural">Xiaoxiao - Mandarin female</option><option value="zh-CN-YunxiNeural">Yunxi - Mandarin male</option><option value="zh-CN-XiaoyiNeural">Xiaoyi - Mandarin female</option><option value="zh-CN-YunjianNeural">Yunjian - Mandarin male</option><option value="zh-CN-XiaobeiNeural">Xiaobei - Mandarin female</option></select></div><div class="field" id="ttsTencentVoiceField" hidden><label for="ttsTencentTestVoice">Tencent voice</label><select id="ttsTencentTestVoice"><option value="101026">101026 - 智希 通用女声</option><option value="101004">101004 - 智云 通用男声</option><option value="101027">101027 - 智梅 通用女声</option><option value="101030">101030 - 智柯 通用男声</option><option value="101011">101011 - 智燕 新闻女声</option><option value="101013">101013 - 智辉 新闻男声</option><option value="101001">101001 - 智瑜 情感女声</option><option value="101019">101019 - 智彤 粤语女声</option><option value="101015">101015 - 智萌 男童声</option><option value="101016">101016 - 智甜 女童声</option></select></div><div class="field" id="ttsRateField"><label for="ttsRate">Edge speed</label><input id="ttsRate" value="+0%" maxlength="8"></div><div class="field" id="ttsTencentSpeedField" hidden><label for="ttsTencentTestSpeed">Tencent speed</label><input id="ttsTencentTestSpeed" type="number" min="-2" max="6" step="0.1" value="0"></div><div class="field" id="ttsVolumeField"><label for="ttsVolume">Edge volume</label><input id="ttsVolume" value="+0%" maxlength="8"></div><div class="field" id="ttsTencentVolumeField" hidden><label for="ttsTencentTestVolume">Tencent volume</label><input id="ttsTencentTestVolume" type="number" min="-10" max="10" step="0.1" value="0"></div><div class="field" id="ttsPitchField"><label for="ttsPitch">Edge pitch</label><input id="ttsPitch" value="+0Hz" maxlength="8"></div></div><div class="actions"><button class="btn" id="ttsSpeakBtn">Speak</button><button class="btn secondary" id="ttsStopBtn">Stop</button><button class="action" id="ttsStatusBtn">TTS status</button></div></div></div>
<div class="card"><h3>Motions</h3><div class="actions"><button class="action" data-motion="nod">Nod</button><button class="action" data-motion="shake">Shake</button><button class="action" data-motion="center">Center</button></div><p class="muted">Motion commands are rejected while a sequence is already running.</p></div>
<div class="card"><h3>Faces</h3><div class="actions"><button class="action" data-face="neutral">Neutral</button><button class="action" data-face="happy">Happy</button><button class="action" data-face="sad">Sad</button><button class="action" data-face="angry">Angry</button><button class="action" data-face="sleepy">Sleepy</button><button class="action" data-face="surprised">Surprised</button></div><p class="muted">Face commands update the expression shown on the display.</p></div>
</div>
</section>
<section class="panel" id="config">
<div class="grid">
<div class="card wide"><h3>WiFi Setup</h3><div class="stack"><div class="notice">Saving WiFi credentials makes StackChan reconnect. Watch the device screen for the new IP address.</div><div class="field"><label for="ssid">SSID</label><input id="ssid" maxlength="32" autocomplete="off"></div><div class="field"><label for="password">Password</label><input id="password" type="password" maxlength="64"></div><div><button class="btn" id="wifiBtn">Save WiFi</button></div></div></div>
<div class="card wide"><h3>LLM Setup</h3><div class="stack"><div class="field"><label for="llmBaseUrl">Base URL</label><input id="llmBaseUrl" maxlength="120" placeholder="https://api.deepseek.com"></div><div class="field"><label for="llmChatPath">Chat path</label><input id="llmChatPath" maxlength="80" placeholder="/chat/completions"></div><div class="field"><label for="llmApiKey">API key</label><input id="llmApiKey" type="password" maxlength="160" placeholder="Leave blank to keep existing key"></div><div class="field"><label for="llmModelInput">Model</label><input id="llmModelInput" maxlength="80" placeholder="deepseek-v4-flash"></div><div class="field"><label for="llmSystemPrompt">System prompt</label><textarea id="llmSystemPrompt" maxlength="512"></textarea></div><div class="miniGrid"><div class="field"><label for="llmThinking">Thinking</label><input id="llmThinking" maxlength="24" placeholder="disabled"></div><div class="field"><label for="llmTemperature">Temperature</label><input id="llmTemperature" type="number" min="0" max="2" step="0.1"></div><div class="field"><label for="llmMaxTokens">Max tokens</label><input id="llmMaxTokens" type="number" min="1" max="4096" step="1"></div><label class="check"><input id="llmTlsVerify" type="checkbox">Verify TLS</label></div><div class="actions"><button class="btn" id="llmLoadBtn">Load LLM</button><button class="btn secondary" id="llmSaveBtn">Save LLM</button></div></div></div>
<div class="card wide"><h3>TTS Setup</h3><div class="stack"><div class="miniGrid"><div class="field"><label for="ttsProviderSelect">Provider</label><select id="ttsProviderSelect"><option value="">Select provider</option><option value="edge">EdgeTTS</option><option value="tencent">Tencent Cloud TTS</option></select></div><label class="check"><input id="ttsFallbackEnabled" type="checkbox" checked>Fallback to EdgeTTS</label><label class="check"><input id="ttsMuted" type="checkbox">Mute TTS output</label></div><div class="configBlock" id="edgeTtsConfig"><h4>EdgeTTS</h4><div class="metric"><span>Credentials</span><b>Not required</b></div></div><div class="configBlock" id="tencentTtsConfig"><h4>Tencent Cloud TTS</h4><div class="miniGrid"><div class="field"><label for="ttsTencentAppId">AppID</label><input id="ttsTencentAppId" maxlength="32"></div><div class="field"><label for="ttsTencentSecretId">SecretID</label><input id="ttsTencentSecretId" maxlength="128"></div><div class="field"><label for="ttsTencentSecretKey">SecretKey</label><input id="ttsTencentSecretKey" type="password" maxlength="128" placeholder="Leave blank to keep existing key"></div></div><p class="muted" id="ttsSecretStatus">SecretKey not configured</p></div><div class="actions"><button class="btn" id="ttsConfigLoadBtn">Load TTS</button><button class="btn secondary" id="ttsConfigSaveBtn">Save TTS</button></div></div></div>
<div class="card"><h3>Setup AP</h3><div class="metric"><span>SSID</span><b id="apSsid">-</b></div><div class="metric"><span>IP</span><b id="apIp">-</b></div><p class="muted">Use the setup AP if the device is not yet on your LAN.</p></div>
</div>
</section>
<section class="panel" id="raw">
<div class="grid"><div class="card full"><h3>Raw JSON</h3><pre class="log json" id="rawJson">{}</pre></div><div class="card full"><h3>Command Log</h3><pre class="log" id="log"></pre></div></div>
</section>
</main>
</div>
<script>
const $=id=>document.getElementById(id);
const nav=[...document.querySelectorAll(".nav button")];
const endpoint=$("endpoint");
const logEl=$("log");
const logs=[];
const maxLogs=120;
const state={base:"",timer:null,chatTimer:null,motor:{pan:0,tilt:45,step:1,busy:false,lastSentAt:0}};
function defaultBase(){return location.protocol.startsWith("http")?location.origin:"";}
endpoint.value=defaultBase();
function log(msg,data){const time=new Date().toLocaleTimeString();let line="["+time+"] "+msg;if(data)line+=" "+JSON.stringify(data);logs.unshift(line);if(logs.length>maxLogs)logs.length=maxLogs;logEl.textContent=logs.join("\n");}
function baseUrl(){let value=endpoint.value.trim();if(!value)value=defaultBase();if(value&&!/^https?:\/\//i.test(value))value="http://"+value;return value.replace(/\/+$/,"");}
async function api(path,opts={}){const res=await fetch(baseUrl()+path,{headers:{"Content-Type":"application/json"},...opts});let data=null;try{data=await res.json();}catch(e){data={ok:false,message:"Non-JSON response"};}if(!res.ok)throw data;return data;}
function fmtMs(ms){if(!ms&&ms!==0)return "-";const s=Math.floor(ms/1000);const h=Math.floor(s/3600);const m=Math.floor((s%3600)/60);return h+"h "+m+"m "+(s%60)+"s";}
function text(id,value){$(id).textContent=(value===undefined||value===null||value==="")?"-":value;}
function hex(n){return Math.max(0,Math.min(255,n|0)).toString(16).padStart(2,"0");}
function colorHex(c){return "#"+hex(c&&c.r)+hex(c&&c.g)+hex(c&&c.b);}
const ledColors={red:"#ff0000",pink:"#ff4fa3",orange:"#ff8800",yellow:"#ffd400",green:"#00cc66",cyan:"#00d5ff",blue:"#0066ff",purple:"#8a2be2",white:"#ffffff",warm_white:"#ffd8a8"};
const ledPresetDefaults={rainbow:20,sparkle:120,breath:12};
const rainbowBg="linear-gradient(90deg,#ff0040,#ffd400,#00cc66,#00d5ff,#0066ff,#8a2be2)";
const tencentVoiceNames={"101026":"智希 通用女声","101004":"智云 通用男声","101027":"智梅 通用女声","101030":"智柯 通用男声","101011":"智燕 新闻女声","101013":"智辉 新闻男声","101001":"智瑜 情感女声","101019":"智彤 粤语女声","101015":"智萌 男童声","101016":"智甜 女童声"};
function setConnected(ok,msg){$("connDot").className="dot "+(ok?"ok":"warn");$("connText").textContent=msg;}
function el(id){return document.getElementById(id);}
function setSelectValue(select,value,label){if(!select)return;const v=value||"";if(v&&![...select.options].some(o=>o.value===v)){select.add(new Option(label||v,v));}select.value=v;}
function tencentVoiceLabel(value){return value?(value+" - "+(tencentVoiceNames[value]||"Custom VoiceType")):"-";}
function renderStatus(d){
text("fwName",d.firmware&&d.firmware.name);text("fwVersion",d.firmware&&d.firmware.version);text("uptime",fmtMs(d.firmware&&d.firmware.uptime_ms));
text("wifiMode",d.wifi&&d.wifi.mode);text("wifiSsid",d.wifi&&d.wifi.ssid);text("wifiIp",d.wifi&&d.wifi.ip);text("wifiRssi",d.wifi&&d.wifi.rssi);
text("faceState",d.face&&d.face.current);text("panState",d.motor?d.motor.pan+" deg":"-");text("tiltState",d.motor?d.motor.tilt+" deg":"-");text("movingState",d.motor&&d.motor.moving?"yes":"no");
if(d.leds)renderLedStatus(d.leds);
if(d.tts){renderTtsStatus(d.tts);}
if(d.llm){text("llmConfigured",d.llm.configured?"yes":"no");text("llmState",d.llm.state);text("llmModel",d.llm.model);text("llmError",d.llm.last_error);}
text("apSsid",d.wifi&&d.wifi.setup_ap_ssid);text("apIp",d.wifi&&d.wifi.setup_ap_ip);
$("rawJson").textContent=JSON.stringify(d,null,2);
if(d.motor){state.motor.pan=Math.round(d.motor.pan);state.motor.tilt=Math.round(d.motor.tilt);syncMotorControls();}
if(d.tts&&d.tts.provider&&$("ttsProviderSelect")&&!$("ttsProviderSelect").value){$("ttsProviderSelect").value=d.tts.provider;syncTtsProviderFields();}
if(d.tts&&d.tts.voice&&(!$("ttsVoiceInput").value||$("ttsVoiceInput").value==="zh-CN-XiaoxiaoNeural"))setSelectValue($("ttsVoiceInput"),d.tts.voice,d.tts.voice);
if(d.tts&&d.tts.voice&&(!$("chatVoice").value||$("chatVoice").value==="zh-CN-XiaoxiaoNeural"))$("chatVoice").value=d.tts.voice;
setConnected(true,d.wifi&&d.wifi.connected?"LAN connected to "+(d.wifi.ip||baseUrl()):"API reachable in "+((d.wifi&&d.wifi.mode)||"device")+" mode");
}
function renderTtsStatus(tts){text("ttsState",tts.state);text("ttsProvider",tts.provider);text("ttsActiveProvider",tts.active_provider);text("ttsConfigured",tts.configured?"yes":"no");text("ttsMutedState",tts.muted?"on":"off");if(el("ttsMuted"))$("ttsMuted").checked=!!tts.muted;text("ttsFallback",tts.fallback_enabled?"on":"off");text("ttsVoice",tts.voice);text("ttsError",tts.last_error);text("ttsFallbackReason",tts.last_fallback_reason);text("ttsTextBytes",tts.text_queue_bytes);text("ttsTextSentences",tts.text_queue_sentences);text("ttsAudioQueue",tts.audio_queue_size);text("ttsAudioBytes",tts.audio_bytes);text("ttsSpoken",tts.spoken_count);}
function syncTtsProviderFields(){const provider=$("ttsProviderSelect").value;const isTencent=provider==="tencent";if(el("edgeTtsConfig"))$("edgeTtsConfig").hidden=isTencent;if(el("tencentTtsConfig"))$("tencentTtsConfig").hidden=!isTencent;if(el("ttsFallbackEnabled"))$("ttsFallbackEnabled").disabled=!isTencent;if(el("ttsProviderTest"))$("ttsProviderTest").value=provider||"Not selected";if(el("ttsEdgeVoiceField"))$("ttsEdgeVoiceField").hidden=isTencent;if(el("ttsTencentVoiceField"))$("ttsTencentVoiceField").hidden=!isTencent;if(el("ttsRateField"))$("ttsRateField").hidden=isTencent;if(el("ttsTencentSpeedField"))$("ttsTencentSpeedField").hidden=!isTencent;if(el("ttsVolumeField"))$("ttsVolumeField").hidden=isTencent;if(el("ttsTencentVolumeField"))$("ttsTencentVolumeField").hidden=!isTencent;if(el("ttsPitchField"))$("ttsPitchField").hidden=isTencent;if(el("ttsRate")&&!$("ttsRate").value.includes("%"))$("ttsRate").value="+0%";}
function renderTtsConfig(d){const tts=d.tts||{};$("ttsProviderSelect").value=tts.provider||"";$("ttsFallbackEnabled").checked=tts.fallback_enabled!==false;$("ttsTencentAppId").value=tts.tencent_app_id||"";$("ttsTencentSecretId").value=tts.tencent_secret_id||"";$("ttsTencentSecretKey").value="";text("ttsSecretStatus",tts.has_secret_key?"SecretKey configured":"SecretKey not configured");setSelectValue($("ttsTencentTestVoice"),tts.tencent_voice_type||"101026",tencentVoiceLabel(tts.tencent_voice_type));if(el("ttsTencentTestSpeed"))$("ttsTencentTestSpeed").value=String(tts.tencent_speed??0);if(el("ttsTencentTestVolume"))$("ttsTencentTestVolume").value=String(tts.tencent_volume??0);syncTtsProviderFields();}
function hasSelectedTtsProvider(){return !!$("ttsProviderSelect").value;}
function syncLedControls(){const preset=$("ledPreset").value;const colorWrap=$("ledColorWrap");const speedField=$("ledSpeedField");const colorSelect=$("ledColorName");const rainbowOption=colorSelect.querySelector("option[value=rainbow]");const allowsRainbowColor=preset==="sparkle"||preset==="breath";if(speedField)speedField.hidden=preset==="none";if(colorWrap)colorWrap.hidden=preset==="rainbow";if(rainbowOption)rainbowOption.hidden=!allowsRainbowColor;if(!allowsRainbowColor&&colorSelect.value==="rainbow")colorSelect.value="red";if(preset!=="none"&&!$("ledSpeed").value)$("ledSpeed").value=ledPresetDefaults[preset]||20;if(ledColors[colorSelect.value])$("ledColor").value=ledColors[colorSelect.value];}
function selectedLedColor(){const value=$("ledColorName").value;return value==="custom"?$("ledColor").value:value;}
function previewHue(h,b){return "hsl("+Math.round(h%360)+" 100% "+Math.round(18+b*42)+"%)";}
function previewSpark(cycle,side,pixel){const x=Math.sin((cycle+1)*(pixel+3)*(side==="left"?13:17))*10000;return x-Math.floor(x);}
function renderLedPreview(){const target=$("ledTarget").value;const enabled=$("ledEnabled").checked;text("ledPowerText",enabled?"On":"Off");const preset=$("ledPreset").value;const color=selectedLedColor();const speed=+$("ledSpeed").value||ledPresetDefaults[preset]||20;const bright=(+$("ledBrightness").value||0)/255;const t=Date.now();["left","right"].forEach(name=>{const active=target==="all"||target===name;const dots=[...$(name+"LedBar").querySelectorAll(".ledDot")];const phase=((t%(60000/speed))/(60000/speed));const smooth=.5-(.5*Math.cos(phase*6.28318530718));dots.forEach((dot,i)=>{let bg="#000";let opacity=1;if(active&&enabled){if(preset==="rainbow"){bg=previewHue(phase*360+i*60,bright);opacity=1;}else if(preset==="sparkle"){const on=previewSpark(Math.floor(t/(60000/speed)),name,i)>.55;const pulse=phase<.5?phase*2:(1-phase)*2;if(on){bg=color==="rainbow"?previewHue(phase*360+i*45,bright):color;opacity=Math.max(.08,bright*pulse);}else{bg="#000";opacity=1;}}else if(preset==="breath"){bg=color==="rainbow"?previewHue(phase*360,bright):color;opacity=Math.max(.08,bright*smooth);}else{bg=color==="rainbow"?previewHue(i*60,bright):color;opacity=Math.max(.08,bright);}}dot.style.background=bg;dot.style.opacity=opacity;});$(name+"LedPreviewText").textContent=active?(enabled?(preset==="none"?"static":preset):"off"):"";});requestAnimationFrame(renderLedPreview);}
function renderLedStatus(leds){["left","right"].forEach(name=>{const led=leds[name];if(!led)return;const label=name[0].toUpperCase()+name.slice(1);const preset=led.preset||"none";text("led"+label+"State",led.configured?(led.enabled?(preset==="none"?"on":preset):"off"):"not set");});}
function renderChatStatus(chat){text("chatState",chat.state);text("chatTextBytes",chat.text_queue_bytes);text("chatTextSentences",chat.text_queue_sentences);text("chatAudioQueue",chat.audio_queue_size);text("chatQueued",chat.queued_count);text("chatSpoken",chat.spoken_count);text("chatError",chat.last_error);if(chat.partial_text!==undefined)$("chatTranscript").textContent=chat.partial_text;}
function renderLlmConfig(d){const llm=d.llm||{};$("llmBaseUrl").value=llm.base_url||"";$("llmChatPath").value=llm.chat_path||"";$("llmModelInput").value=llm.model||"";$("llmSystemPrompt").value=llm.system_prompt||"";$("llmThinking").value=llm.thinking||"";$("llmTemperature").value=llm.temperature??"";$("llmMaxTokens").value=llm.max_tokens??"";$("llmTlsVerify").checked=!!llm.tls_verify;$("llmApiKey").value="";}
async function refresh(){try{const d=await api("/api/status");renderStatus(d);log("status ok");return d;}catch(e){setConnected(false,e.message||e.error||"Connection failed");log("status failed",e);throw e;}}
function startPolling(){clearInterval(state.timer);state.timer=setInterval(()=>refresh().catch(()=>{}),5000);}
function clamp(value,min,max){return Math.max(min,Math.min(max,value));}
function syncMotorControls(){text("panOut",state.motor.pan+" deg");text("tiltOut",state.motor.tilt+" deg");}
function setMotorBusy(busy){state.motor.busy=busy;document.querySelectorAll("[data-motor-dx],#centerBtn").forEach(btn=>btn.disabled=busy);}
function sleep(ms){return new Promise(resolve=>setTimeout(resolve,ms));}
async function waitMotorSlot(){const wait=Math.max(0,140-(Date.now()-state.motor.lastSentAt));if(wait>0)await sleep(wait);state.motor.lastSentAt=Date.now();}
async function sendMotor(pan,tilt){if(state.motor.busy)return null;setMotorBusy(true);try{await waitMotorSlot();const body={pan:clamp(Math.round(pan),-120,120),tilt:clamp(Math.round(tilt),0,90),speed:clamp(+$("speed").value||300,50,600)};const d=await api("/api/motor",{method:"POST",body:JSON.stringify(body)});state.motor.pan=body.pan;state.motor.tilt=body.tilt;syncMotorControls();return d;}finally{setMotorBusy(false);}}
nav.forEach(btn=>btn.addEventListener("click",()=>{nav.forEach(b=>b.classList.remove("active"));btn.classList.add("active");document.querySelectorAll(".panel").forEach(p=>p.classList.remove("active"));$(btn.dataset.panel).classList.add("active");$("pageTitle").textContent=btn.textContent;}));
document.querySelectorAll("[data-step]").forEach(btn=>btn.addEventListener("click",()=>{state.motor.step=+btn.dataset.step;document.querySelectorAll("[data-step]").forEach(b=>b.classList.toggle("active",b===btn));}));
document.querySelectorAll("[data-motor-dx]").forEach(btn=>btn.addEventListener("click",async()=>{const dx=+btn.dataset.motorDx*state.motor.step;const dy=+btn.dataset.motorDy*state.motor.step;try{const d=await sendMotor(state.motor.pan+dx,state.motor.tilt+dy);if(d){log("motor moved",d);refresh().catch(()=>{});}}catch(e){log("motor failed",e);}}));
document.querySelectorAll("[data-face]").forEach(btn=>btn.addEventListener("click",async()=>{try{const d=await api("/api/face",{method:"POST",body:JSON.stringify({face:btn.dataset.face})});log("face set",d);refresh().catch(()=>{});}catch(e){log("face failed",e);}}));
document.querySelectorAll("[data-motion]").forEach(btn=>btn.addEventListener("click",async()=>{try{const d=await api("/api/motion",{method:"POST",body:JSON.stringify({motion:btn.dataset.motion})});log("motion started",d);setTimeout(()=>refresh().catch(()=>{}),250);}catch(e){log("motion failed",e);}}));
$("ledBrightness").addEventListener("input",()=>text("ledBrightnessOut",$("ledBrightness").value));
$("ledColor").addEventListener("input",()=>{$("ledColorName").value="custom";syncLedControls();});
$("ledColorName").addEventListener("change",()=>syncLedControls());
$("ledPreset").addEventListener("change",()=>{$("ledSpeed").value=ledPresetDefaults[$("ledPreset").value]||"";syncLedControls();});
$("ledApplyBtn").addEventListener("click",async()=>{const target=$("ledTarget").value;const preset=$("ledPreset").value;const body={strip:target,enabled:$("ledEnabled").checked,brightness:+$("ledBrightness").value};let path="/api/leds";if(preset&&preset!=="none"){path="/api/leds/preset";body.preset=preset;body.speed=+$("ledSpeed").value||ledPresetDefaults[preset]||20;if(preset!=="rainbow")body.color=selectedLedColor();}else{body.color=selectedLedColor();if(body.color==="rainbow")body.color="red";}try{if(target!=="all"){const other=target==="left"?"right":"left";await api("/api/leds",{method:"POST",body:JSON.stringify({strip:other,enabled:false})});}const d=await api(path,{method:"POST",body:JSON.stringify(body)});log("led set",d);if(d.leds)renderLedStatus(d.leds);refresh().catch(()=>{});}catch(e){log("led failed",e);}});
syncLedControls();
renderLedPreview();
endpoint.addEventListener("keydown",e=>{if(e.key==="Enter")refresh().then(startPolling).catch(()=>{});});
endpoint.addEventListener("blur",()=>refresh().then(startPolling).catch(()=>{}));
$("ttsProviderSelect").addEventListener("change",syncTtsProviderFields);
$("ttsConfigLoadBtn").addEventListener("click",async()=>{try{const d=await api("/api/tts/config");renderTtsConfig(d);log("tts config loaded",{provider:d.tts&&d.tts.provider,has_secret_key:d.tts&&d.tts.has_secret_key});}catch(e){log("tts config load failed",e);}});
$("ttsConfigSaveBtn").addEventListener("click",async()=>{const body={provider:$("ttsProviderSelect").value,fallback_enabled:$("ttsFallbackEnabled").checked,tencent_app_id:$("ttsTencentAppId").value.trim(),tencent_secret_id:$("ttsTencentSecretId").value.trim()};const key=$("ttsTencentSecretKey").value.trim();if(key)body.tencent_secret_key=key;try{const d=await api("/api/tts/config",{method:"POST",body:JSON.stringify(body)});renderTtsConfig(d);log("tts config saved",{provider:d.tts&&d.tts.provider,has_secret_key:d.tts&&d.tts.has_secret_key});refresh().catch(()=>{});}catch(e){log("tts config save failed",e);}});
$("ttsMuted").addEventListener("change",async()=>{const muted=$("ttsMuted").checked;try{const d=await api("/api/tts/mute",{method:"POST",body:JSON.stringify({muted})});log("tts mute saved",{muted:d.tts&&d.tts.muted});if(d.tts)renderTtsStatus(d.tts);refresh().catch(()=>{});}catch(e){$("ttsMuted").checked=!muted;log("tts mute failed",e);refresh().catch(()=>{});}});
$("centerBtn").addEventListener("click",async()=>{try{const d=await sendMotor(0,45);if(d){log("motor centered",d);refresh().catch(()=>{});}}catch(e){log("center failed",e);}});
$("ttsSpeakBtn").addEventListener("click",async()=>{const isTencent=$("ttsProviderSelect").value==="tencent";const body={text:$("ttsText").value.trim(),voice:$("ttsVoiceInput").value.trim()||"zh-CN-XiaoxiaoNeural",rate:$("ttsRate").value.trim()||"+0%",volume:$("ttsVolume").value.trim()||"+0%",pitch:$("ttsPitch").value.trim()||"+0Hz",interrupt:$("ttsInterrupt").checked};if(isTencent){body.tencent_voice_type=$("ttsTencentTestVoice").value.trim()||"101026";body.tencent_speed=+$("ttsTencentTestSpeed").value||0;body.tencent_volume=+$("ttsTencentTestVolume").value||0;}if(!body.text){log("tts failed",{error:"missing_text"});return;}if(!hasSelectedTtsProvider()){log("tts failed",{error:"tts_not_configured"});return;}try{const d=await api("/api/tts",{method:"POST",body:JSON.stringify(body)});log("tts started",d);refresh().catch(()=>{});setTimeout(()=>refresh().catch(()=>{}),2500);}catch(e){log("tts failed",e);refresh().catch(()=>{});}});
$("ttsStopBtn").addEventListener("click",async()=>{try{const d=await api("/api/tts/stop",{method:"POST",body:"{}"});log("tts stopped",d);refresh().catch(()=>{});}catch(e){log("tts stop failed",e);refresh().catch(()=>{});}});
async function pollChat(keepGoing=false){try{const d=await api("/api/chat");renderChatStatus(d);log("chat status",d);const active=["streaming","queued","speaking","synthesizing","playing"].includes(d.state);if(keepGoing&&active){clearTimeout(state.chatTimer);state.chatTimer=setTimeout(()=>pollChat(true),900);}else if(!active){clearTimeout(state.chatTimer);refresh().catch(()=>{});}return d;}catch(e){log("chat status failed",e);throw e;}}
$("ttsStatusBtn").addEventListener("click",async()=>{try{const d=await api("/api/tts");log("tts status",d);if(d.tts)renderTtsStatus(d.tts);}catch(e){log("tts status failed",e);}});
$("chatSendBtn").addEventListener("click",async()=>{const body={message:$("chatMessage").value.trim(),speak:$("chatSpeak").checked,interrupt_tts:$("chatInterrupt").checked,voice:$("chatVoice").value.trim()||"zh-CN-XiaoxiaoNeural",rate:$("chatRate").value.trim()||"+0%",volume:$("chatVolume").value.trim()||"+0%",pitch:$("chatPitch").value.trim()||"+0Hz"};if(!body.message){log("chat failed",{error:"missing_message"});return;}if(body.speak&&!hasSelectedTtsProvider()){log("chat failed",{error:"tts_not_configured"});return;}try{$("chatTranscript").textContent="";const d=await api("/api/chat",{method:"POST",body:JSON.stringify(body)});log("chat started",d);clearTimeout(state.chatTimer);state.chatTimer=setTimeout(()=>pollChat(true),500);}catch(e){log("chat failed",e);pollChat(false).catch(()=>{});}});
$("chatStopBtn").addEventListener("click",async()=>{try{const d=await api("/api/chat/stop",{method:"POST",body:"{}"});log("chat stopped",d);clearTimeout(state.chatTimer);pollChat(false).catch(()=>{});refresh().catch(()=>{});}catch(e){log("chat stop failed",e);}});
$("chatStatusBtn").addEventListener("click",()=>pollChat(false).catch(()=>{}));
$("llmLoadBtn").addEventListener("click",async()=>{try{const d=await api("/api/llm");renderLlmConfig(d);log("llm loaded",{model:d.llm&&d.llm.model,has_api_key:d.llm&&d.llm.has_api_key});}catch(e){log("llm load failed",e);}});
$("llmSaveBtn").addEventListener("click",async()=>{const body={base_url:$("llmBaseUrl").value.trim(),chat_path:$("llmChatPath").value.trim(),model:$("llmModelInput").value.trim(),system_prompt:$("llmSystemPrompt").value,thinking:$("llmThinking").value.trim(),temperature:+$("llmTemperature").value,max_tokens:+$("llmMaxTokens").value,tls_verify:$("llmTlsVerify").checked};const key=$("llmApiKey").value.trim();if(key)body.api_key=key;if(!$("llmTemperature").value)delete body.temperature;if(!$("llmMaxTokens").value)delete body.max_tokens;try{const d=await api("/api/llm",{method:"POST",body:JSON.stringify(body)});log("llm saved",{model:d.llm&&d.llm.model,has_api_key:d.llm&&d.llm.has_api_key});$("llmApiKey").value="";refresh().catch(()=>{});}catch(e){log("llm save failed",e);}});
$("wifiBtn").addEventListener("click",async()=>{try{const body={ssid:$("ssid").value,password:$("password").value};const d=await api("/api/wifi",{method:"POST",body:JSON.stringify(body)});log("wifi saved",d);setConnected(false,"Reconnecting");}catch(e){log("wifi failed",e);}});
syncMotorControls();
if(endpoint.value){refresh().then(startPolling).then(()=>{$("llmLoadBtn").click();$("ttsConfigLoadBtn").click();}).catch(()=>{});}else log("enter device endpoint");
</script>
</body>
</html>)STACKCHAN_HTML";
}  // namespace

void HttpApi::begin(DeviceConfig& config, StackChanWifiManager& wifiManager, MotionController& motionController,
                    FaceRenderer& faceRenderer, DisplayStatus& displayStatus, TtsController& ttsController,
                    LlmController& llmController, LedStripController& ledStripController)
{
    config_           = &config;
    wifiManager_      = &wifiManager;
    motionController_ = &motionController;
    faceRenderer_     = &faceRenderer;
    displayStatus_    = &displayStatus;
    ttsController_    = &ttsController;
    llmController_    = &llmController;
    ledStripController_ = &ledStripController;
    registerRoutes();
    server_.begin();
    Serial.println("[http] server started on port 80");
}

void HttpApi::loop()
{
    server_.handleClient();
}

void HttpApi::registerRoutes()
{
    server_.enableCORS(true);
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
    server_.on("/api/status", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/face", HTTP_POST, [this]() { handleFace(); });
    server_.on("/api/face", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/motor", HTTP_POST, [this]() { handleMotor(); });
    server_.on("/api/motor", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/motion", HTTP_POST, [this]() { handleMotion(); });
    server_.on("/api/motion", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/leds", HTTP_GET, [this]() { handleLedStatus(); });
    server_.on("/api/leds", HTTP_POST, [this]() { handleLeds(); });
    server_.on("/api/leds", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/leds/preset", HTTP_POST, [this]() { handleLeds(true); });
    server_.on("/api/leds/preset", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/tts", HTTP_GET, [this]() { handleTtsStatus(); });
    server_.on("/api/tts", HTTP_POST, [this]() { handleTts(); });
    server_.on("/api/tts", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/tts/config", HTTP_GET, [this]() { handleTtsConfig(); });
    server_.on("/api/tts/config", HTTP_POST, [this]() { handleSaveTtsConfig(); });
    server_.on("/api/tts/config", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/tts/stop", HTTP_POST, [this]() { handleTtsStop(); });
    server_.on("/api/tts/stop", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/tts/mute", HTTP_POST, [this]() { handleTtsMute(); });
    server_.on("/api/tts/mute", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/llm", HTTP_GET, [this]() { handleLlmConfig(); });
    server_.on("/api/llm", HTTP_POST, [this]() { handleSaveLlmConfig(); });
    server_.on("/api/llm", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/chat", HTTP_GET, [this]() { handleChatStatus(); });
    server_.on("/api/chat", HTTP_POST, [this]() { handleChat(); });
    server_.on("/api/chat", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/chat/stop", HTTP_POST, [this]() { handleChatStop(); });
    server_.on("/api/chat/stop", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.on("/api/wifi", HTTP_POST, [this]() { handleWifi(); });
    server_.on("/api/wifi", HTTP_OPTIONS, [this]() { handleOptions(); });
    server_.onNotFound([this]() { handleNotFound(); });
}

void HttpApi::handleStatus()
{
    JsonDocument doc;
    const auto wifi = wifiManager_->snapshot();
    const auto motor = motionController_->status();

    doc["firmware"]["name"]       = kFirmwareName;
    doc["firmware"]["version"]    = kFirmwareVersion;
    doc["firmware"]["uptime_ms"]  = millis();
    doc["wifi"]["mode"]           = wifiManager_->modeName();
    doc["wifi"]["connected"]      = wifi.connected;
    doc["wifi"]["ssid"]           = wifi.ssid;
    doc["wifi"]["ip"]             = wifi.ip;
    doc["wifi"]["rssi"]           = wifi.rssi;
    doc["wifi"]["setup_ap_ssid"]  = wifi.apSsid;
    doc["wifi"]["setup_ap_ip"]    = wifi.apIp;
    doc["face"]["current"]        = faceRenderer_->currentName();
    doc["motor"]["pan"]           = motor.panDegrees;
    doc["motor"]["tilt"]          = motor.tiltDegrees;
    doc["motor"]["moving"]        = motor.moving;
    doc["motor"]["active_motion"] = motionController_->activeMotionName();
    writeLedStatus(doc);
    const auto tts                = ttsController_->status();
    doc["tts"]["state"]           = tts.state;
    doc["tts"]["voice"]           = tts.voice;
    doc["tts"]["last_error"]      = tts.lastError;
    doc["tts"]["provider"]        = tts.provider;
    doc["tts"]["active_provider"] = tts.activeProvider;
    doc["tts"]["configured"]      = tts.configured;
    doc["tts"]["fallback_enabled"] = tts.fallbackEnabled;
    doc["tts"]["muted"]           = tts.muted;
    doc["tts"]["last_fallback_reason"] = tts.lastFallbackReason;
    doc["tts"]["audio_bytes"]     = tts.audioBytes;
    doc["tts"]["text_queue_bytes"]     = tts.textQueueBytes;
    doc["tts"]["text_queue_sentences"] = tts.textQueueSentences;
    doc["tts"]["audio_queue_size"]     = tts.audioQueueSize;
    doc["tts"]["spoken_count"]         = tts.spokenCount;
    doc["tts"]["queued_count"]         = tts.queuedCount;
    const auto llm                = llmController_->status();
    LlmConfig llmConfig;
    config_->getLlmConfig(llmConfig);
    doc["llm"]["configured"]      = !llmConfig.baseUrl.isEmpty() && !llmConfig.apiKey.isEmpty() && !llmConfig.model.isEmpty();
    doc["llm"]["state"]           = llm.state;
    doc["llm"]["model"]           = llm.model.isEmpty() ? llmConfig.model : llm.model;
    doc["llm"]["last_error"]      = llm.lastError;
    doc["llm"]["updated_ms"]      = llm.updatedMs;

    sendJson(doc);
}

void HttpApi::handleFace()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    const String face = body["face"] | "";
    if (!faceRenderer_->setFace(face)) {
        sendError(400, "unknown_face", "Face must be neutral, happy, sad, angry, sleepy, or surprised");
        return;
    }

    displayStatus_->showFace();
    JsonDocument response;
    response["ok"]              = true;
    response["face"]["current"] = faceRenderer_->currentName();
    sendJson(response);
}

void HttpApi::handleMotor()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    if (!body["pan"].is<int>() || !body["tilt"].is<int>()) {
        sendError(400, "missing_angle", "pan and tilt are required integer degrees");
        return;
    }

    const int pan = body["pan"];
    const int tilt = body["tilt"];
    const int speed = body["speed"] | MotionController::kDefaultSpeed;
    String error;
    if (!motionController_->moveTo(pan, tilt, speed, error)) {
        sendError(error == "rate_limited" || error == "motion_busy" ? 429 : 400, error, "Motor command rejected");
        return;
    }

    JsonDocument response;
    const auto motor = motionController_->status();
    response["ok"]            = true;
    response["motor"]["pan"]  = motor.panDegrees;
    response["motor"]["tilt"] = motor.tiltDegrees;
    response["motor"]["speed"] = speed;
    sendJson(response);
}

void HttpApi::handleMotion()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    const String motion = body["motion"] | "";
    String error;
    if (!motionController_->startMotion(motion, error)) {
        sendError(error == "motion_busy" ? 429 : 400, error, "Motion command rejected");
        return;
    }

    JsonDocument response;
    response["ok"]     = true;
    response["motion"] = motionController_->activeMotionName();
    sendJson(response);
}

void HttpApi::handleTtsConfig()
{
    TtsConfig config;
    if (!config_->getTtsConfig(config)) {
        sendError(500, "config_read_failed", "TTS config could not be read");
        return;
    }

    JsonDocument response;
    response["ok"] = true;
    response["tts"]["provider"] = config.provider;
    response["tts"]["fallback_enabled"] = config.fallbackEnabled;
    response["tts"]["tencent_app_id"] = config.tencentAppId;
    response["tts"]["tencent_secret_id"] = config.tencentSecretId;
    response["tts"]["has_secret_key"] = !config.tencentSecretKey.isEmpty();
    response["tts"]["tencent_voice_type"] = config.tencentVoiceType;
    response["tts"]["tencent_sample_rate"] = config.tencentSampleRate;
    response["tts"]["tencent_codec"] = config.tencentCodec;
    response["tts"]["tencent_speed"] = config.tencentSpeed;
    response["tts"]["tencent_volume"] = config.tencentVolume;
    sendJson(response);
}

void HttpApi::handleSaveTtsConfig()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    TtsConfig config;
    config_->getTtsConfig(config);
    if (body["provider"].is<const char*>()) {
        config.provider = body["provider"].as<String>();
    }
    if (body["fallback_enabled"].is<bool>()) {
        config.fallbackEnabled = body["fallback_enabled"];
    }
    if (body["tencent_app_id"].is<const char*>()) {
        config.tencentAppId = body["tencent_app_id"].as<String>();
    }
    if (body["tencent_secret_id"].is<const char*>()) {
        config.tencentSecretId = body["tencent_secret_id"].as<String>();
    }
    if (body["tencent_secret_key"].is<const char*>()) {
        config.tencentSecretKey = body["tencent_secret_key"].as<String>();
    }
    if (body["tencent_voice_type"].is<const char*>()) {
        config.tencentVoiceType = body["tencent_voice_type"].as<String>();
    }
    if (body["tencent_speed"].is<float>() || body["tencent_speed"].is<int>()) {
        config.tencentSpeed = body["tencent_speed"].as<float>();
    }
    if (body["tencent_volume"].is<float>() || body["tencent_volume"].is<int>()) {
        config.tencentVolume = body["tencent_volume"].as<float>();
    }
    config.tencentSampleRate = 16000;
    config.tencentCodec = "pcm";

    if (!config_->saveTtsConfig(config)) {
        sendError(400, "invalid_tts_config", "TTS config was not accepted");
        return;
    }
    config_->getTtsConfig(config);

    JsonDocument response;
    response["ok"] = true;
    response["tts"]["provider"] = config.provider;
    response["tts"]["fallback_enabled"] = config.fallbackEnabled;
    response["tts"]["tencent_app_id"] = config.tencentAppId;
    response["tts"]["tencent_secret_id"] = config.tencentSecretId;
    response["tts"]["has_secret_key"] = !config.tencentSecretKey.isEmpty();
    response["tts"]["tencent_voice_type"] = config.tencentVoiceType;
    response["tts"]["tencent_sample_rate"] = config.tencentSampleRate;
    response["tts"]["tencent_codec"] = config.tencentCodec;
    response["tts"]["tencent_speed"] = config.tencentSpeed;
    response["tts"]["tencent_volume"] = config.tencentVolume;
    sendJson(response);
}

void HttpApi::handleTtsStatus()
{
    const auto tts = ttsController_->status();
    JsonDocument response;
    response["ok"]                 = true;
    response["tts"]["state"]       = tts.state;
    response["tts"]["voice"]       = tts.voice;
    response["tts"]["last_error"]  = tts.lastError;
    response["tts"]["provider"]    = tts.provider;
    response["tts"]["active_provider"] = tts.activeProvider;
    response["tts"]["configured"]  = tts.configured;
    response["tts"]["fallback_enabled"] = tts.fallbackEnabled;
    response["tts"]["muted"]       = tts.muted;
    response["tts"]["last_fallback_reason"] = tts.lastFallbackReason;
    response["tts"]["audio_bytes"] = tts.audioBytes;
    response["tts"]["updated_ms"]  = tts.updatedMs;
    response["tts"]["text_queue_bytes"]     = tts.textQueueBytes;
    response["tts"]["text_queue_sentences"] = tts.textQueueSentences;
    response["tts"]["audio_queue_size"]     = tts.audioQueueSize;
    response["tts"]["spoken_count"]         = tts.spokenCount;
    response["tts"]["queued_count"]         = tts.queuedCount;
    sendJson(response);
}

void HttpApi::handleTts()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    TtsRequest request;
    request.text      = body["text"] | "";
    request.voice     = body["voice"] | "zh-CN-XiaoxiaoNeural";
    request.rate      = body["rate"] | "+0%";
    request.volume    = body["volume"] | "+0%";
    request.pitch     = body["pitch"] | "+0Hz";
    if (body["tencent_voice_type"].is<const char*>()) {
        request.tencentVoiceType = body["tencent_voice_type"].as<String>();
    }
    if (body["tencent_speed"].is<float>() || body["tencent_speed"].is<int>()) {
        request.hasTencentSpeed = true;
        request.tencentSpeed = body["tencent_speed"].as<float>();
    }
    if (body["tencent_volume"].is<float>() || body["tencent_volume"].is<int>()) {
        request.hasTencentVolume = true;
        request.tencentVolume = body["tencent_volume"].as<float>();
    }
    request.interrupt = body["interrupt"] | false;

    String error;
    if (!ttsController_->speak(request, error)) {
        int status = 400;
        if (error == "tts_busy" || error == "tts_stop_timeout") {
            status = 429;
        } else if (error == "no_wifi" || error == "time_sync_failed") {
            status = 503;
        } else if (error == "tts_not_ready" || error == "tts_not_configured" ||
                   error == "tencent_tts_not_configured" || error == "config_read_failed") {
            status = 503;
        }
        sendError(status, error, "TTS command rejected");
        return;
    }

    const auto tts = ttsController_->status();
    JsonDocument response;
    response["ok"]           = true;
    response["tts"]["state"] = tts.state;
    response["tts"]["voice"] = tts.voice;
    response["tts"]["provider"] = tts.provider;
    response["tts"]["active_provider"] = tts.activeProvider;
    response["tts"]["muted"] = tts.muted;
    sendJson(response, 202);
}

void HttpApi::handleTtsStop()
{
    String error;
    if (!ttsController_->stop(error) && error != "tts_idle") {
        sendError(400, error, "TTS stop command rejected");
        return;
    }

    const auto tts = ttsController_->status();
    JsonDocument response;
    response["ok"]           = true;
    response["tts"]["state"] = tts.state;
    response["tts"]["voice"] = tts.voice;
    response["tts"]["provider"] = tts.provider;
    response["tts"]["active_provider"] = tts.activeProvider;
    response["tts"]["muted"] = tts.muted;
    sendJson(response);
}

void HttpApi::handleTtsMute()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }
    if (!body["muted"].is<bool>()) {
        sendError(400, "missing_muted", "muted must be a boolean");
        return;
    }

    ttsController_->setMuted(body["muted"]);

    const auto tts = ttsController_->status();
    JsonDocument response;
    response["ok"]                 = true;
    response["tts"]["state"]       = tts.state;
    response["tts"]["voice"]       = tts.voice;
    response["tts"]["last_error"]  = tts.lastError;
    response["tts"]["provider"]    = tts.provider;
    response["tts"]["active_provider"] = tts.activeProvider;
    response["tts"]["configured"]  = tts.configured;
    response["tts"]["fallback_enabled"] = tts.fallbackEnabled;
    response["tts"]["muted"]       = tts.muted;
    response["tts"]["last_fallback_reason"] = tts.lastFallbackReason;
    response["tts"]["audio_bytes"] = tts.audioBytes;
    response["tts"]["updated_ms"]  = tts.updatedMs;
    response["tts"]["text_queue_bytes"]     = tts.textQueueBytes;
    response["tts"]["text_queue_sentences"] = tts.textQueueSentences;
    response["tts"]["audio_queue_size"]     = tts.audioQueueSize;
    response["tts"]["spoken_count"]         = tts.spokenCount;
    response["tts"]["queued_count"]         = tts.queuedCount;
    sendJson(response);
}

void HttpApi::handleLlmConfig()
{
    LlmConfig config;
    if (!config_->getLlmConfig(config)) {
        sendError(500, "config_read_failed", "LLM config could not be read");
        return;
    }

    JsonDocument response;
    response["ok"] = true;
    response["llm"]["base_url"] = config.baseUrl;
    response["llm"]["chat_path"] = config.chatPath;
    response["llm"]["has_api_key"] = !config.apiKey.isEmpty();
    response["llm"]["model"] = config.model;
    response["llm"]["system_prompt"] = config.systemPrompt;
    response["llm"]["thinking"] = config.thinkingType;
    response["llm"]["temperature"] = config.temperature;
    response["llm"]["max_tokens"] = config.maxTokens;
    response["llm"]["tls_verify"] = config.tlsVerify;
    sendJson(response);
}

void HttpApi::handleSaveLlmConfig()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    LlmConfig config;
    config_->getLlmConfig(config);
    if (body["base_url"].is<const char*>()) {
        config.baseUrl = body["base_url"].as<String>();
    }
    if (body["chat_path"].is<const char*>()) {
        config.chatPath = body["chat_path"].as<String>();
    }
    if (body["api_key"].is<const char*>()) {
        config.apiKey = body["api_key"].as<String>();
    }
    if (body["model"].is<const char*>()) {
        config.model = body["model"].as<String>();
    }
    if (body["system_prompt"].is<const char*>()) {
        config.systemPrompt = body["system_prompt"].as<String>();
    }
    if (body["thinking"].is<const char*>()) {
        config.thinkingType = body["thinking"].as<String>();
    }
    if (body["temperature"].is<float>() || body["temperature"].is<int>()) {
        config.temperature = body["temperature"].as<float>();
    }
    if (body["max_tokens"].is<int>()) {
        config.maxTokens = body["max_tokens"];
    }
    if (body["tls_verify"].is<bool>()) {
        config.tlsVerify = body["tls_verify"];
    }

    if (!config_->saveLlmConfig(config)) {
        sendError(400, "invalid_llm_config", "LLM config was not accepted");
        return;
    }

    JsonDocument response;
    response["ok"] = true;
    response["llm"]["base_url"] = config.baseUrl;
    response["llm"]["chat_path"] = config.chatPath;
    response["llm"]["has_api_key"] = !config.apiKey.isEmpty();
    response["llm"]["model"] = config.model;
    sendJson(response);
}

void HttpApi::handleChatStatus()
{
    const auto llm = llmController_->status();
    const auto tts = ttsController_->status();
    String state = llm.state;
    if ((llm.state == "done" || llm.state == "idle") &&
        (tts.state == "playing" || tts.state == "synthesizing" || tts.state == "queued")) {
        state = tts.state == "playing" ? "speaking" : tts.state;
    }

    JsonDocument response;
    response["ok"] = true;
    response["state"] = state;
    response["partial_text"] = llm.partialText;
    response["text_queue_bytes"] = tts.textQueueBytes;
    response["text_queue_sentences"] = tts.textQueueSentences;
    response["audio_queue_size"] = tts.audioQueueSize;
    response["spoken_count"] = tts.spokenCount;
    response["queued_count"] = llm.queuedCount;
    response["last_error"] = llm.lastError.isEmpty() ? tts.lastError : llm.lastError;
    response["updated_ms"] = llm.updatedMs;
    sendJson(response);
}

void HttpApi::handleChat()
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    LlmChatRequest request;
    request.message = body["message"] | "";
    request.speak = body["speak"] | true;
    request.interruptTts = body["interrupt_tts"] | true;
    request.voice = body["voice"] | "zh-CN-XiaoxiaoNeural";
    request.rate = body["rate"] | "+0%";
    request.volume = body["volume"] | "+0%";
    request.pitch = body["pitch"] | "+0Hz";

    if (request.speak) {
        String ttsError;
        if (!ttsController_->isConfigured(ttsError)) {
            sendError(503, ttsError, "Chat speak path is missing TTS configuration");
            return;
        }
    }

    String error;
    if (!llmController_->chat(request, error)) {
        int status = 400;
        if (error == "llm_busy" || error == "llm_stop_timeout") {
            status = 429;
        } else if (error == "llm_not_configured" || error == "llm_not_ready" ||
                   error == "tts_not_configured" || error == "tencent_tts_not_configured" ||
                   error == "config_read_failed") {
            status = 503;
        }
        sendError(status, error, "Chat command rejected");
        return;
    }

    const auto llm = llmController_->status();
    JsonDocument response;
    response["ok"] = true;
    response["state"] = llm.state;
    response["model"] = llm.model;
    sendJson(response, 202);
}

void HttpApi::handleChatStop()
{
    String error;
    const bool llmStopped = llmController_->stop(error);
    String ttsError;
    ttsController_->stop(ttsError);
    if (!llmStopped && error != "llm_idle") {
        sendError(400, error, "Chat stop command rejected");
        return;
    }

    JsonDocument response;
    response["ok"] = true;
    response["state"] = llmController_->status().state;
    sendJson(response);
}

void HttpApi::handleLedStatus()
{
    JsonDocument response;
    response["ok"] = true;
    writeLedStatus(response);
    sendJson(response);
}

void HttpApi::handleLeds(bool requirePreset)
{
    JsonDocument body;
    String parseError;
    if (!parseJsonBody(body, parseError)) {
        sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                  parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON");
        return;
    }

    String target = "all";
    if (body["strip"].is<const char*>()) {
        target = body["strip"].as<String>();
    } else if (body["target"].is<const char*>()) {
        target = body["target"].as<String>();
    }

    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;
    bool colorRainbow = false;
    const char* colorName = "";
    const bool hasColor = body["color"].is<const char*>() || body["r"].is<int>() || body["red"].is<int>() ||
                          body["g"].is<int>() || body["green"].is<int>() || body["b"].is<int>() ||
                          body["blue"].is<int>();
    const bool hasPreset = body["preset"].is<const char*>();
    if (requirePreset && !hasPreset) {
        sendError(400, "missing_led_preset", "Specify preset for /api/leds/preset");
        return;
    }

    const bool hasEnabled = body["enabled"].is<bool>() || body["on"].is<bool>();
    const bool enabled = body["enabled"].is<bool>() ? body["enabled"].as<bool>() : (body["on"] | true);
    const bool hasBrightnessField = !body["brightness"].isNull();
    const bool hasBrightness = body["brightness"].is<int>();
    int brightness = 0;
    if (hasBrightnessField && !hasBrightness) {
        sendError(400, "invalid_brightness", "LED brightness must be an integer from 0 to 255");
        return;
    }
    if (hasBrightness) {
        brightness = body["brightness"];
        if (brightness < 0 || brightness > LedStripController::kMaxBrightness) {
            sendError(400, "invalid_brightness", "LED brightness must be an integer from 0 to 255");
            return;
        }
    }

    const bool hasSpeed = hasPreset && !body["speed"].isNull();
    uint16_t speed = 0;
    if (hasPreset && hasSpeed) {
        if (!body["speed"].is<int>()) {
            sendError(400, "invalid_speed", "LED preset speed must be an integer from 1 to 600");
            return;
        }
        const int speedValue = body["speed"];
        if (speedValue < LedStripController::kMinPresetSpeed || speedValue > LedStripController::kMaxPresetSpeed) {
            sendError(400, "invalid_speed", "LED preset speed must be an integer from 1 to 600");
            return;
        }
        speed = static_cast<uint16_t>(speedValue);
    }

    if (hasColor && !parseRgbColor(body, hasPreset, red, green, blue, colorRainbow, colorName, parseError)) {
        sendError(400, parseError, "LED color must be a known name, #RRGGBB, or integer RGB values from 0 to 255");
        return;
    }

    String error;
    if (hasPreset) {
        if (body["index"].is<int>()) {
            sendError(400, "invalid_led_command", "LED presets cannot target a single pixel");
            return;
        }
        if (!ledStripController_->setPreset(target, body["preset"].as<String>(), hasEnabled, enabled, hasColor,
                                            colorRainbow, red, green, blue, colorName, hasBrightness,
                                            static_cast<uint8_t>(brightness), hasSpeed, speed, error)) {
            sendError(error == "led_not_configured" ? 503 : 400, error, "LED preset command rejected");
            return;
        }
    } else if (body["index"].is<int>()) {
        if (!hasColor) {
            sendError(400, "missing_color", "Pixel commands require a color");
            return;
        }
        if (!ledStripController_->setPixel(target, body["index"], red, green, blue, error)) {
            sendError(error == "led_not_configured" ? 503 : 400, error, "LED pixel command rejected");
            return;
        }
    } else {
        if (!hasColor && !hasEnabled && !hasBrightness) {
            sendError(400, "missing_led_command", "Specify enabled, on, color, or brightness");
            return;
        }
        if (!ledStripController_->setStrip(target, hasEnabled, enabled, hasColor, red, green, blue, hasBrightness,
                                           static_cast<uint8_t>(brightness), colorName, error)) {
            sendError(error == "led_not_configured" ? 503 : 400, error, "LED command rejected");
            return;
        }
    }

    JsonDocument response;
    response["ok"] = true;
    writeLedStatus(response);
    sendJson(response);
}

void HttpApi::handleWifi()
{
    String ssid;
    String password;

    if (server_.hasArg("ssid")) {
        ssid     = server_.arg("ssid");
        password = server_.arg("password");
    } else {
        JsonDocument body;
        String parseError;
        if (!parseJsonBody(body, parseError)) {
            sendError(parseError == "body_too_large" ? 413 : 400, parseError.isEmpty() ? "invalid_json" : parseError,
                      parseError == "body_too_large" ? "Request body is too large" : "Request body must be JSON or form data");
            return;
        }
        ssid     = body["ssid"] | "";
        password = body["password"] | "";
    }

    String error;
    if (!wifiManager_->saveAndReconnect(ssid, password, error)) {
        sendError(400, error, "WiFi credentials were not accepted");
        return;
    }

    displayStatus_->showConnecting(ssid);

    if (server_.hasArg("ssid")) {
        server_.send(200, "text/html",
                     "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' "
                     "content='width=device-width,initial-scale=1'><title>StackChan WiFi</title></head><body><h1>WiFi "
                     "saved</h1><p>StackChan is reconnecting. Watch the device screen for the IP address.</p></body></html>");
        return;
    }

    JsonDocument response;
    response["ok"]           = true;
    response["wifi"]["ssid"] = ssid;
    response["wifi"]["mode"] = wifiManager_->modeName();
    sendJson(response);
}

void HttpApi::handleRoot()
{
    server_.send_P(200, "text/html", kRootPage);
}

void HttpApi::handleOptions()
{
    server_.sendHeader("Access-Control-Allow-Origin", "*");
    server_.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
    server_.sendHeader("Access-Control-Allow-Headers", "Content-Type");
    server_.send(204);
}

void HttpApi::handleNotFound()
{
    if (server_.uri().startsWith("/api/")) {
        sendError(404, "not_found", "API route not found");
        return;
    }
    handleRoot();
}

bool HttpApi::parseJsonBody(JsonDocument& doc, String& error)
{
    const String body = server_.arg("plain");
    error = "";
    if (body.isEmpty()) {
        return false;
    }
    if (body.length() > kMaxJsonBodyBytes) {
        error = "body_too_large";
        return false;
    }
    return deserializeJson(doc, body) == DeserializationError::Ok;
}

bool HttpApi::parseRgbColor(JsonDocument& body, bool allowRainbow, uint8_t& red, uint8_t& green, uint8_t& blue,
                            bool& colorRainbow, const char*& colorName, String& error)
{
    colorRainbow = false;
    colorName = "";
    if (body["color"].is<const char*>()) {
        String color = body["color"].as<String>();
        color.trim();
        color.toLowerCase();
        if (color == "rainbow") {
            if (!allowRainbow) {
                error = "invalid_color";
                return false;
            }
            colorRainbow = true;
            return true;
        }
        for (const auto& namedColor : kNamedLedColors) {
            if (color == namedColor.name) {
                red = namedColor.red;
                green = namedColor.green;
                blue = namedColor.blue;
                colorName = namedColor.name;
                return true;
            }
        }
        if (color.startsWith("#")) {
            color.remove(0, 1);
        }
        if (color.length() != 6) {
            error = "invalid_color";
            return false;
        }
        for (size_t i = 0; i < color.length(); ++i) {
            if (!isxdigit(static_cast<unsigned char>(color[i]))) {
                error = "invalid_color";
                return false;
            }
        }
        const uint32_t value = strtoul(color.c_str(), nullptr, 16);
        red = static_cast<uint8_t>((value >> 16) & 0xff);
        green = static_cast<uint8_t>((value >> 8) & 0xff);
        blue = static_cast<uint8_t>(value & 0xff);
        return true;
    }

    const bool hasR = body["r"].is<int>() || body["red"].is<int>();
    const bool hasG = body["g"].is<int>() || body["green"].is<int>();
    const bool hasB = body["b"].is<int>() || body["blue"].is<int>();
    if (!hasR || !hasG || !hasB) {
        error = "invalid_color";
        return false;
    }
    const int r = body["r"].is<int>() ? body["r"].as<int>() : body["red"].as<int>();
    const int g = body["g"].is<int>() ? body["g"].as<int>() : body["green"].as<int>();
    const int b = body["b"].is<int>() ? body["b"].as<int>() : body["blue"].as<int>();
    if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) {
        error = "invalid_color";
        return false;
    }
    red = static_cast<uint8_t>(r);
    green = static_cast<uint8_t>(g);
    blue = static_cast<uint8_t>(b);
    colorName = "";
    return true;
}

void HttpApi::writeLedStatus(JsonDocument& doc)
{
    JsonObject leds = doc["leds"].to<JsonObject>();
    for (size_t i = 0; i < ledStripController_->stripCount(); ++i) {
        const auto state = ledStripController_->status(i);
        JsonObject strip = leds[state.name].to<JsonObject>();
        strip["configured"] = state.configured;
        strip["first_index"] = state.firstIndex;
        strip["count"] = state.count;
        strip["enabled"] = state.enabled;
        strip["brightness"] = state.brightness;
        strip["preset"] = state.preset;
        strip["speed"] = state.speed;
        strip["color_name"] = state.colorName;
        strip["color_mode"] = state.colorMode;
        strip["updated_ms"] = state.updatedMs;
        strip["color"]["r"] = state.red;
        strip["color"]["g"] = state.green;
        strip["color"]["b"] = state.blue;
    }
}

void HttpApi::sendJson(JsonDocument& doc, int status)
{
    String body;
    serializeJson(doc, body);
    server_.send(status, "application/json", body);
}

void HttpApi::sendError(int status, const String& code, const String& message)
{
    JsonDocument doc;
    doc["ok"]      = false;
    doc["error"]   = code;
    doc["message"] = message;
    sendJson(doc, status);
}
