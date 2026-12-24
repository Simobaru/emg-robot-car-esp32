#include <WiFi.h>
#include <WebServer.h>

// ═══════════════════════════════════════════════════════════
// CREDENCIALES WiFi
// ═══════════════════════════════════════════════════════════
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);

// ═══════════════════════════════════════════════════════════
// PINES L298N
// ═══════════════════════════════════════════════════════════
const int IN1 = 13, IN2 = 12;
const int IN3 = 14, IN4 = 27;

String estadoActual = "stop";
unsigned long tiempoUltimoComando = 0;
const unsigned long TIMEOUT_MS = 3000;

// ═══════════════════════════════════════════════════════════
// MOTORES
// ═══════════════════════════════════════════════════════════
void motorStop()      { digitalWrite(IN1,LOW);  digitalWrite(IN2,LOW);  digitalWrite(IN3,LOW);  digitalWrite(IN4,LOW);  estadoActual="stop"; }
void motorAdelante()  { digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);  estadoActual="adelante"; }
void motorAtras()     { digitalWrite(IN1,LOW);  digitalWrite(IN2,HIGH); digitalWrite(IN3,LOW);  digitalWrite(IN4,HIGH); estadoActual="atras"; }
void motorIzquierda() { digitalWrite(IN1,LOW);  digitalWrite(IN2,HIGH); digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);  estadoActual="izquierda"; }
void motorDerecha()   { digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);  digitalWrite(IN3,LOW);  digitalWrite(IN4,HIGH); estadoActual="derecha"; }

void handleComando(String cmd) {
  tiempoUltimoComando = millis();
  if      (cmd=="adelante")  motorAdelante();
  else if (cmd=="atras")     motorAtras();
  else if (cmd=="izquierda") motorIzquierda();
  else if (cmd=="derecha")   motorDerecha();
  else                       motorStop();
  server.sendHeader("Access-Control-Allow-Origin","*");
  server.send(200,"text/plain",estadoActual);
}

// ═══════════════════════════════════════════════════════════
// PÁGINA 1 — /  → CONTROL TÁCTIL
// ═══════════════════════════════════════════════════════════
const char PAGINA_CONTROL[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="es"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>CTRL // CARRITO</title>
<style>
:root{--bg:#0a0a0f;--panel:#0f0f1a;--border:#1e1e3a;--accent:#00ffe0;--accent2:#ff003c;--dim:#3a3a5c;--text:#c8c8e8;--glow:0 0 12px #00ffe066,0 0 40px #00ffe022;--glow-red:0 0 12px #ff003c66,0 0 40px #ff003c22;}
*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent;}
body{background:var(--bg);color:var(--text);font-family:'Courier New',monospace;min-height:100vh;display:flex;flex-direction:column;align-items:center;justify-content:center;overflow:hidden;user-select:none;}
body::before{content:'';position:fixed;inset:0;background:repeating-linear-gradient(0deg,transparent,transparent 2px,rgba(0,255,224,0.015) 2px,rgba(0,255,224,0.015) 4px);pointer-events:none;z-index:100;}
body::after{content:'';position:fixed;inset:0;background-image:linear-gradient(rgba(0,255,224,0.04) 1px,transparent 1px),linear-gradient(90deg,rgba(0,255,224,0.04) 1px,transparent 1px);background-size:40px 40px;pointer-events:none;z-index:0;}
.container{position:relative;z-index:10;width:min(420px,95vw);padding:20px;}
.header{display:flex;align-items:center;justify-content:space-between;margin-bottom:6px;border-bottom:1px solid var(--border);padding-bottom:12px;}
.title{font-size:clamp(28px,8vw,42px);font-weight:bold;letter-spacing:8px;color:var(--accent);text-shadow:var(--glow);line-height:1;}
.subtitle{font-size:10px;color:var(--dim);letter-spacing:3px;margin-top:4px;}
.badge{display:flex;flex-direction:column;align-items:flex-end;gap:4px;}
.dot{width:8px;height:8px;border-radius:50%;background:var(--accent);box-shadow:var(--glow);animation:pulse 1.5s ease-in-out infinite;}
@keyframes pulse{0%,100%{opacity:1;transform:scale(1);}50%{opacity:0.4;transform:scale(0.8);}}
.uptime{font-size:9px;color:var(--dim);letter-spacing:1px;}
.status-bar{background:var(--panel);border:1px solid var(--border);border-radius:6px;padding:8px 14px;margin-bottom:16px;display:flex;align-items:center;justify-content:space-between;font-size:11px;letter-spacing:2px;}
.status-label{color:var(--dim);}
.status-value{color:var(--accent);text-shadow:var(--glow);text-transform:uppercase;font-size:13px;font-weight:bold;transition:all 0.2s;}
.control-panel{background:var(--panel);border:1px solid var(--border);border-radius:12px;padding:20px;margin-bottom:16px;position:relative;overflow:hidden;}
.control-panel::before{content:'';position:absolute;top:-1px;left:20%;right:20%;height:1px;background:linear-gradient(90deg,transparent,var(--accent),transparent);}
.dpad{display:grid;grid-template-columns:1fr 1fr 1fr;grid-template-rows:1fr 1fr 1fr;gap:10px;width:fit-content;margin:0 auto;}
.btn{width:clamp(75px,20vw,95px);height:clamp(75px,20vw,95px);border-radius:10px;border:1px solid var(--border);background:#0d0d1e;color:var(--text);font-family:'Courier New',monospace;font-size:22px;cursor:pointer;display:flex;align-items:center;justify-content:center;flex-direction:column;gap:4px;transition:all 0.1s ease;position:relative;overflow:hidden;-webkit-tap-highlight-color:transparent;touch-action:none;}
.btn span.label{font-size:8px;letter-spacing:2px;color:var(--dim);}
.btn::after{content:'';position:absolute;inset:0;background:radial-gradient(circle at center,var(--accent) 0%,transparent 70%);opacity:0;transition:opacity 0.15s;}
.btn.active::after{opacity:0.12;}
.btn.active{border-color:var(--accent);color:var(--accent);box-shadow:var(--glow),inset 0 0 20px rgba(0,255,224,0.05);transform:scale(0.95);}
.btn-stop{background:#1a0a10;border-color:#2a0a15;}
.btn-stop.active{border-color:var(--accent2);color:var(--accent2);box-shadow:var(--glow-red),inset 0 0 20px rgba(255,0,60,0.05);}
.btn-stop::after{background:radial-gradient(circle at center,var(--accent2) 0%,transparent 70%);}
.empty{visibility:hidden;pointer-events:none;}
.direction-viz{width:50px;height:50px;margin:0 auto 14px;position:relative;}
.dir-arrow{position:absolute;font-size:14px;transition:opacity 0.2s,filter 0.2s;opacity:0.15;}
.dir-arrow.on{opacity:1;filter:drop-shadow(0 0 6px var(--accent));}
.dir-n{top:0;left:50%;transform:translateX(-50%);}
.dir-s{bottom:0;left:50%;transform:translateX(-50%);}
.dir-w{left:0;top:50%;transform:translateY(-50%);}
.dir-e{right:0;top:50%;transform:translateY(-50%);}
.dir-dot{width:8px;height:8px;background:var(--accent);border-radius:50%;position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);box-shadow:var(--glow);transition:transform 0.15s ease;}
.info-row{display:flex;gap:8px;}
.info-card{flex:1;background:var(--panel);border:1px solid var(--border);border-radius:6px;padding:8px 10px;font-size:9px;letter-spacing:1.5px;color:var(--dim);}
.info-card strong{display:block;color:var(--text);font-size:12px;margin-top:2px;letter-spacing:1px;}
.keyboard-hint{text-align:center;font-size:9px;color:var(--dim);letter-spacing:2px;margin-top:10px;opacity:0.5;}
.ping-ok{color:var(--accent)!important;}.ping-slow{color:#ffaa00!important;}.ping-err{color:var(--accent2)!important;}
.nav-links{display:flex;gap:8px;margin-top:12px;}
.neuro-link{flex:1;display:block;text-align:center;padding:10px;background:var(--panel);border:1px solid var(--border);border-radius:8px;color:var(--accent);text-decoration:none;font-size:11px;letter-spacing:2px;transition:all 0.2s;}
.neuro-link:hover{border-color:var(--accent);box-shadow:var(--glow);}
.emg-link{flex:1;display:block;text-align:center;padding:10px;background:var(--panel);border:1px solid rgba(191,90,242,0.3);border-radius:8px;color:#bf5af2;text-decoration:none;font-size:11px;letter-spacing:2px;transition:all 0.2s;}
.emg-link:hover{border-color:#bf5af2;box-shadow:0 0 12px #bf5af266;}
</style></head><body>
<div class="container">
  <div class="header">
    <div><div class="title">CTRL</div><div class="subtitle">// CARRITO DIFERENCIAL ESP32</div></div>
    <div class="badge"><div class="dot"></div><div class="uptime" id="uptime">00:00</div></div>
  </div>
  <div class="status-bar">
    <span class="status-label">ESTADO //</span>
    <span class="status-value" id="statusVal">DETENIDO</span>
  </div>
  <div class="control-panel">
    <div class="direction-viz">
      <div class="dir-arrow dir-n" id="dn">▲</div>
      <div class="dir-arrow dir-s" id="ds">▼</div>
      <div class="dir-arrow dir-w" id="dw">◀</div>
      <div class="dir-arrow dir-e" id="de">▶</div>
      <div class="dir-dot" id="ddot"></div>
    </div>
    <div class="dpad">
      <div class="empty"></div>
      <button class="btn" id="btn-adelante">▲<span class="label">ADELANTE</span></button>
      <div class="empty"></div>
      <button class="btn" id="btn-izquierda">◀<span class="label">IZQ</span></button>
      <button class="btn btn-stop" id="btn-stop">■<span class="label">STOP</span></button>
      <button class="btn" id="btn-derecha">▶<span class="label">DER</span></button>
      <div class="empty"></div>
      <button class="btn" id="btn-atras">▼<span class="label">ATRÁS</span></button>
      <div class="empty"></div>
    </div>
  </div>
  <div class="info-row">
    <div class="info-card">RED<strong>SibaruInfinix</strong></div>
    <div class="info-card">IP<strong id="ipVal">--</strong></div>
    <div class="info-card">PING<strong id="pingVal">-- ms</strong></div>
  </div>
  <div class="nav-links">
    <a class="neuro-link" href="/neuro">⬡ NEUROCONTROL →</a>
    <a class="emg-link" href="/emg">⚡ EMG DATASET →</a>
  </div>
  <div class="keyboard-hint">WASD / FLECHAS EN PC | ESPACIO = STOP</div>
</div>
<script>
const LABELS={adelante:'AVANZANDO',atras:'RETROCEDIENDO',izquierda:'GIRANDO IZQ',derecha:'GIRANDO DER',stop:'DETENIDO'};
const DIR_MAP={adelante:'dn',atras:'ds',izquierda:'dw',derecha:'de'};
let comandoActivo=null,intervalo=null;
const startTime=Date.now();
document.getElementById('ipVal').textContent=window.location.hostname;
setInterval(()=>{const s=Math.floor((Date.now()-startTime)/1000);const m=Math.floor(s/60),ss=s%60;document.getElementById('uptime').textContent=String(m).padStart(2,'0')+':'+String(ss).padStart(2,'0');},1000);
function actualizarUI(cmd){document.getElementById('statusVal').textContent=LABELS[cmd]||'DETENIDO';document.querySelectorAll('.btn').forEach(b=>b.classList.remove('active'));const b=document.getElementById('btn-'+cmd);if(b)b.classList.add('active');['dn','ds','dw','de'].forEach(id=>document.getElementById(id).classList.remove('on'));if(DIR_MAP[cmd])document.getElementById(DIR_MAP[cmd]).classList.add('on');const dot=document.getElementById('ddot');const moves={adelante:'translateY(-8px)',atras:'translateY(8px)',izquierda:'translateX(-8px)',derecha:'translateX(8px)'};dot.style.transform='translate(-50%,-50%) '+(moves[cmd]||'');}
async function enviar(cmd){const t0=Date.now();const el=document.getElementById('pingVal');try{const r=await fetch('/'+cmd,{method:'GET',cache:'no-store',signal:AbortSignal.timeout(5000)});if(r.ok){const ms=Date.now()-t0;el.textContent=ms+' ms';el.className=ms<200?'ping-ok':ms<500?'ping-slow':'ping-err';}}catch(e){el.textContent='ERR';el.className='ping-err';}}
function presionar(cmd){if(comandoActivo===cmd)return;comandoActivo=cmd;actualizarUI(cmd);enviar(cmd);if(cmd!=='stop'){clearInterval(intervalo);intervalo=setInterval(()=>enviar(cmd),2000);}}
function soltar(){if(!comandoActivo||comandoActivo==='stop')return;clearInterval(intervalo);comandoActivo=null;actualizarUI('stop');enviar('stop');}
const acciones={'btn-adelante':'adelante','btn-atras':'atras','btn-izquierda':'izquierda','btn-derecha':'derecha','btn-stop':'stop'};
Object.entries(acciones).forEach(([id,cmd])=>{const btn=document.getElementById(id);const esStop=cmd==='stop';btn.addEventListener('touchstart',e=>{e.preventDefault();presionar(cmd);},{passive:false});if(!esStop){btn.addEventListener('touchend',e=>{e.preventDefault();soltar();},{passive:false});btn.addEventListener('touchcancel',e=>{e.preventDefault();soltar();},{passive:false});}btn.addEventListener('mousedown',()=>presionar(cmd));if(!esStop){btn.addEventListener('mouseup',soltar);btn.addEventListener('mouseleave',soltar);}});
const KEY_MAP={ArrowUp:'adelante',w:'adelante',W:'adelante',ArrowDown:'atras',s:'atras',S:'atras',ArrowLeft:'izquierda',a:'izquierda',A:'izquierda',ArrowRight:'derecha',d:'derecha',D:'derecha',' ':'stop'};
const keysDown=new Set();
document.addEventListener('keydown',e=>{if(keysDown.has(e.key))return;const cmd=KEY_MAP[e.key];if(!cmd)return;keysDown.add(e.key);e.preventDefault();presionar(cmd);});
document.addEventListener('keyup',e=>{const cmd=KEY_MAP[e.key];if(!cmd)return;keysDown.delete(e.key);if(cmd!=='stop'&&keysDown.size===0)soltar();});
window.addEventListener('touchmove',e=>e.preventDefault(),{passive:false});
</script></body></html>
)rawliteral";

// ═══════════════════════════════════════════════════════════
// PÁGINA 2 — /neuro → NEUROCONTROL (EMG SIMULADO)
// ═══════════════════════════════════════════════════════════
const char PAGINA_NEURO[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="es"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>NEUROCONTROL // EMG</title>
<style>
:root{
  --bg:#060810;--panel:#0c1020;--border:#1a2040;
  --cyan:#00ffe0;--green:#00ff96;--red:#ff3c50;
  --yellow:#ffc800;--blue:#1e64ff;--dim:#304060;
  --text:#d0d8f0;
  --glow-c:0 0 10px #00ffe066;--glow-g:0 0 10px #00ff9666;
  --glow-r:0 0 10px #ff3c5066;--glow-y:0 0 10px #ffc80066;
}
*{box-sizing:border-box;margin:0;padding:0;}
body{background:var(--bg);color:var(--text);font-family:'Courier New',monospace;min-height:100vh;overflow-x:hidden;user-select:none;}
body::before{content:'';position:fixed;inset:0;background-image:linear-gradient(rgba(0,255,224,0.03) 1px,transparent 1px),linear-gradient(90deg,rgba(0,255,224,0.03) 1px,transparent 1px);background-size:32px 32px;pointer-events:none;z-index:0;}
.header{position:relative;z-index:10;display:flex;align-items:center;justify-content:space-between;padding:12px 20px;border-bottom:1px solid var(--border);background:rgba(12,16,32,0.95);}
.header-title{font-size:clamp(14px,3vw,20px);font-weight:bold;letter-spacing:6px;color:var(--cyan);text-shadow:var(--glow-c);}
.header-sub{font-size:9px;color:var(--dim);letter-spacing:3px;margin-top:2px;}
.nav-links{display:flex;gap:8px;}
.back-link{color:var(--dim);text-decoration:none;font-size:10px;letter-spacing:2px;border:1px solid var(--border);padding:6px 12px;border-radius:4px;transition:all 0.2s;}
.back-link:hover{color:var(--cyan);border-color:var(--cyan);}
.emg-link{color:#bf5af2;text-decoration:none;font-size:10px;letter-spacing:2px;border:1px solid rgba(191,90,242,0.3);padding:6px 12px;border-radius:4px;transition:all 0.2s;}
.emg-link:hover{border-color:#bf5af2;}
.flow-bar{position:relative;z-index:10;display:flex;align-items:center;justify-content:center;gap:8px;padding:8px 20px;background:rgba(8,12,24,0.9);border-bottom:1px solid var(--border);font-size:10px;letter-spacing:1px;flex-wrap:wrap;}
.flow-item{color:var(--dim);transition:color 0.3s,text-shadow 0.3s;}
.flow-item.active{color:var(--cyan);text-shadow:var(--glow-c);}
.flow-arrow{color:#1a2840;}
.main{position:relative;z-index:10;display:grid;grid-template-columns:1fr 1fr 1fr;gap:12px;padding:12px 16px;max-width:1400px;margin:0 auto;}
@media(max-width:900px){.main{grid-template-columns:1fr 1fr;}}
@media(max-width:600px){.main{grid-template-columns:1fr;}}
.panel{background:var(--panel);border:1px solid var(--border);border-radius:10px;overflow:hidden;position:relative;}
.panel::before{content:'';position:absolute;top:-1px;left:15%;right:15%;height:1px;background:linear-gradient(90deg,transparent,var(--cyan),transparent);opacity:0.5;}
.panel-header{padding:10px 14px 6px;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid var(--border);}
.panel-title{font-size:10px;letter-spacing:3px;color:var(--cyan);font-weight:bold;}
.panel-sub{font-size:8px;color:var(--dim);letter-spacing:1px;}
.panel-body{padding:12px;}
.levers-row{display:flex;gap:20px;justify-content:center;padding:12px 8px;}
.lever-wrap{display:flex;flex-direction:column;align-items:center;gap:6px;flex:1;max-width:140px;}
.lever-name{font-size:9px;letter-spacing:2px;font-weight:bold;}
.lever-name.L{color:var(--cyan);}
.lever-name.R{color:var(--green);}
.lever-slot{width:32px;height:100px;background:#050810;border-radius:16px;border:2px solid var(--border);position:relative;cursor:pointer;overflow:visible;}
.lever-slot.L{border-color:rgba(0,255,224,0.3);}
.lever-slot.R{border-color:rgba(0,255,150,0.3);}
.lever-slot.L.active{border-color:var(--cyan);box-shadow:0 0 14px rgba(0,255,224,0.45);}
.lever-slot.R.active{border-color:var(--green);box-shadow:0 0 14px rgba(0,255,150,0.45);}
.lever-track-line{position:absolute;left:50%;width:2px;transform:translateX(-50%);background:var(--border);border-radius:1px;top:14px;bottom:14px;transition:background 0.25s;}
.lever-track-line.L.active{background:var(--cyan);}
.lever-track-line.R.active{background:var(--green);}
.lever-handle{width:28px;height:28px;border-radius:50%;position:absolute;left:50%;transform:translateX(-50%);cursor:pointer;transition:top 0.25s ease,box-shadow 0.25s;z-index:2;}
.lever-handle.L{background:radial-gradient(circle at 40% 35%,#00ffe0,#008870);}
.lever-handle.R{background:radial-gradient(circle at 40% 35%,#00ff96,#008850);}
.lever-handle.L.active{box-shadow:0 0 18px rgba(0,255,224,0.9);}
.lever-handle.R.active{box-shadow:0 0 18px rgba(0,255,150,0.9);}
.lever-status{font-size:9px;font-weight:bold;letter-spacing:2px;}
.lever-status.L{color:var(--cyan);}
.lever-status.R{color:var(--green);}
.lever-val{font-size:10px;font-weight:bold;letter-spacing:1px;}
.lever-val.L{color:var(--cyan);}
.lever-val.R{color:var(--green);}
.lever-hint{font-size:8px;color:var(--dim);letter-spacing:1px;text-align:center;}
.lever-bar-wrap{width:80px;height:5px;background:#0a0f1e;border-radius:3px;border:1px solid var(--border);}
.lever-bar{height:100%;border-radius:3px;width:0%;transition:width 0.08s;}
.lever-bar.L{background:var(--cyan);}
.lever-bar.R{background:var(--green);}
.emg-canvas{width:100%;height:75px;display:block;background:#050810;border-radius:4px;}
.nn-canvas{width:100%;height:220px;display:block;}
.decision-box{text-align:center;padding:12px;}
.decision-label{font-size:9px;letter-spacing:3px;color:var(--dim);margin-bottom:6px;}
.decision-value{font-size:clamp(16px,3.5vw,26px);font-weight:bold;letter-spacing:4px;margin-bottom:10px;min-height:34px;transition:color 0.3s;}
.decision-bars{display:flex;flex-direction:column;gap:5px;}
.dbar-row{display:flex;align-items:center;gap:8px;font-size:9px;}
.dbar-name{width:56px;letter-spacing:1px;}
.dbar-track{flex:1;height:8px;background:#0a0f1e;border-radius:4px;border:1px solid var(--border);}
.dbar-fill{height:100%;border-radius:4px;width:0%;transition:width 0.25s;}
.dbar-val{width:34px;text-align:right;color:var(--dim);}
.robot-canvas{width:100%;height:180px;display:block;}
.robot-state{text-align:center;font-size:10px;letter-spacing:3px;padding:6px;border-top:1px solid var(--border);transition:color 0.3s;}
.span2{grid-column:span 2;}
@media(max-width:600px){.span2{grid-column:span 1;}}
.ping-badge{font-size:8px;padding:2px 8px;border-radius:3px;background:rgba(0,255,224,0.08);color:var(--cyan);border:1px solid rgba(0,255,224,0.2);}
.sig-legend{display:flex;justify-content:space-between;font-size:8px;color:var(--dim);margin-top:3px;letter-spacing:1px;}
</style></head><body>
<div class="header">
  <div><div class="header-title">NEUROCONTROL</div><div class="header-sub">// EMG SIMULADO → 9-PERCEP → WTA → CARRITO</div></div>
  <div class="nav-links">
    <a class="back-link" href="/">← CTRL</a>
    <a class="emg-link" href="/emg">⚡ EMG REAL →</a>
  </div>
</div>
<div class="flow-bar">
  <span class="flow-item" id="fi0">⚡ EMG</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi1">∿ RECTIF</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi2">◈ FILTRO</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi3">○×9 PERCEP</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi4">Σ ACUM</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi5">⚔ WTA</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi6">🤖 CARRITO</span>
</div>
<div class="main">
  <div class="panel">
    <div class="panel-header"><span class="panel-title">EMG INPUT</span><span class="panel-sub">señal simulada</span></div>
    <div class="panel-body" style="padding:8px;">
      <div class="levers-row">
        <div class="lever-wrap">
          <div class="lever-name L">BRAZO IZQ</div>
          <div class="lever-slot L" id="slotL"><div class="lever-track-line L" id="trackL"></div><div class="lever-handle L" id="handleL"></div></div>
          <div class="lever-status L" id="statusL">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar L" id="barL"></div></div>
          <div class="lever-val L" id="valL">0.00</div>
          <div class="lever-hint">click = toggle</div>
        </div>
        <div class="lever-wrap">
          <div class="lever-name R">BRAZO DER</div>
          <div class="lever-slot R" id="slotR"><div class="lever-track-line R" id="trackR"></div><div class="lever-handle R" id="handleR"></div></div>
          <div class="lever-status R" id="statusR">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar R" id="barR"></div></div>
          <div class="lever-val R" id="valR">0.00</div>
          <div class="lever-hint">click = toggle</div>
        </div>
      </div>
      <canvas class="emg-canvas" id="canvasRaw" height="75"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ raw</span><span>SEÑAL EMG</span><span style="color:var(--green)">— DER raw</span></div>
    </div>
  </div>
  <div class="panel">
    <div class="panel-header"><span class="panel-title">SEÑAL PROCESADA</span><span class="panel-sub">rectif + low-pass</span></div>
    <div class="panel-body" style="padding:8px;">
      <canvas class="emg-canvas" id="canvasRect" height="75"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>ENVOLVENTE</span><span style="color:var(--green)">— DER</span></div>
      <canvas class="emg-canvas" id="canvasFilt" height="75" style="margin-top:6px;"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>LOW-PASS τ</span><span style="color:var(--green)">— DER</span></div>
    </div>
  </div>
  <div class="panel">
    <div class="panel-header"><span class="panel-title">RED NEURONAL</span><span class="panel-sub">9-percep → Σ → WTA</span></div>
    <div class="panel-body" style="padding:4px;"><canvas class="nn-canvas" id="canvasNN" height="220"></canvas></div>
  </div>
  <div class="panel">
    <div class="panel-header"><span class="panel-title">DECISIÓN WTA</span><span class="panel-sub">winner-take-all</span></div>
    <div class="panel-body">
      <div class="decision-box">
        <div class="decision-label">GANADOR</div>
        <div class="decision-value" id="decisionText" style="color:#304060;">STANDBY</div>
        <div class="decision-bars">
          <div class="dbar-row"><span class="dbar-name" style="color:var(--cyan)">Σ IZQ</span><div class="dbar-track"><div class="dbar-fill" id="dbarL" style="background:var(--cyan);"></div></div><span class="dbar-val" id="dvalL">0.00</span></div>
          <div class="dbar-row"><span class="dbar-name" style="color:var(--green)">Σ DER</span><div class="dbar-track"><div class="dbar-fill" id="dbarR" style="background:var(--green);"></div></div><span class="dbar-val" id="dvalR">0.00</span></div>
          <div class="dbar-row"><span class="dbar-name" style="color:var(--yellow)">ΔWTA</span><div class="dbar-track"><div class="dbar-fill" id="dbarD" style="background:var(--yellow);"></div></div><span class="dbar-val" id="dvalD">0.00</span></div>
        </div>
      </div>
      <div style="text-align:center;margin-top:8px;"><span class="ping-badge" id="pingBadge">PING -- ms</span></div>
    </div>
  </div>
  <div class="panel span2">
    <div class="panel-header"><span class="panel-title">ROBOT DIFERENCIAL</span><span class="panel-sub">vista superior · tiempo real</span></div>
    <canvas class="robot-canvas" id="canvasRobot" height="180"></canvas>
    <div class="robot-state" id="robotState" style="color:var(--dim);">● STANDBY</div>
  </div>
</div>
<script>
const TAU=[0.05,0.10,0.15,0.20,0.25,0.30,0.40,0.55,0.70];
const GAIN=[2.0,1.8,1.6,1.4,1.2,1.0,0.9,0.8,0.7];
const W_PERCEP=[0.15,0.14,0.13,0.12,0.11,0.10,0.09,0.08,0.07];
const N_PERCEP=9,WTA_INHIBICION=1.5;
let percepL=new Array(N_PERCEP).fill(0),percepR=new Array(N_PERCEP).fill(0);
let acumL=0,acumR=0,wtaL=0,wtaR=0;
function activacionPercep(x,tau,gain){if(x<=tau)return 0;return Math.min(1,(x-tau)*gain);}
function calcAcumulativa(arr){let s=0;for(let i=0;i<N_PERCEP;i++)s+=arr[i]*W_PERCEP[i];return 1/(1+Math.exp(-8*(s-0.3)));}
function forwardRed(fL,fR){for(let i=0;i<N_PERCEP;i++){percepL[i]=activacionPercep(fL,TAU[i],GAIN[i]);percepR[i]=activacionPercep(fR,TAU[i],GAIN[i]);}acumL=calcAcumulativa(percepL);acumR=calcAcumulativa(percepR);wtaL=Math.max(0,acumL-WTA_INHIBICION*acumR);wtaR=Math.max(0,acumR-WTA_INHIBICION*acumL);}
let activeL=false,activeR=false,decayL=0,decayR=0;
const BUF=80,ALPHA=0.12;
let rawLB=new Array(BUF).fill(0),rawRB=new Array(BUF).fill(0);
let rectLB=new Array(BUF).fill(0),rectRB=new Array(BUF).fill(0);
let filtLB=new Array(BUF).fill(0),filtRB=new Array(BUF).fill(0);
let filtPL=0,filtPR=0;
function simEMG(active,decay){if(active){const base=decay*0.82;const noise=(Math.random()-0.5)*0.28*decay;const burst=Math.abs((Math.random()-0.5)*0.35*decay);return Math.min(1,Math.max(0,base+noise+burst));}return Math.abs((Math.random()-0.5)*0.035);}
function setupLever(slotId,handleId,trackId,statusId,side){
  const slot=document.getElementById(slotId),handle=document.getElementById(handleId),track=document.getElementById(trackId),status=document.getElementById(statusId);
  const MAX_TOP=72,MIN_TOP=0;let isOn=false;
  function setOn(on){isOn=on;handle.style.transition='top 0.25s ease,box-shadow 0.25s';handle.style.top=on?MIN_TOP+'px':MAX_TOP+'px';slot.classList.toggle('active',on);track.classList.toggle('active',on);handle.classList.toggle('active',on);status.textContent=on?'ON':'OFF';if(side==='L'){activeL=on;if(on)decayL=1.0;}else{activeR=on;if(on)decayR=1.0;}}
  function toggle(e){e.preventDefault();e.stopPropagation();setOn(!isOn);}
  slot.addEventListener('click',toggle);handle.addEventListener('click',toggle);
  slot.addEventListener('touchend',toggle,{passive:false});handle.addEventListener('touchend',toggle,{passive:false});
  handle.style.top=MAX_TOP+'px';
}
setupLever('slotL','handleL','trackL','statusL','L');
setupLever('slotR','handleR','trackR','statusR','R');
const cvRaw=document.getElementById('canvasRaw'),cvRect=document.getElementById('canvasRect'),cvFilt=document.getElementById('canvasFilt'),cvNN=document.getElementById('canvasNN'),cvRobot=document.getElementById('canvasRobot');
function resizeAll(){[cvRaw,cvRect,cvFilt].forEach(c=>{c.width=c.offsetWidth;});cvNN.width=cvNN.offsetWidth;cvRobot.width=cvRobot.offsetWidth;}
resizeAll();window.addEventListener('resize',resizeAll);
function drawSig(canvas,dL,dR,cL,cR){const ctx=canvas.getContext('2d');const w=canvas.width,h=canvas.height;ctx.fillStyle='#050810';ctx.fillRect(0,0,w,h);ctx.strokeStyle='rgba(20,40,70,0.7)';ctx.lineWidth=1;for(let i=1;i<4;i++){ctx.beginPath();ctx.moveTo(0,h*i/4);ctx.lineTo(w,h*i/4);ctx.stroke();}drawLine(ctx,dL,w,h,cL);drawLine(ctx,dR,w,h,cR);}
function drawLine(ctx,data,w,h,color){ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=1.5;const s=w/(data.length-1);data.forEach((v,i)=>{const x=i*s,y=h-v*h*0.88-h*0.04;i===0?ctx.moveTo(x,y):ctx.lineTo(x,y);});ctx.stroke();}
function drawNeuron(ctx,x,y,r,v,baseColor,label){const rgb=baseColor==='#00ffe0'?'0,255,224':baseColor==='#00ff96'?'0,255,150':baseColor==='#ffc800'?'255,200,0':'48,64,96';const grd=ctx.createRadialGradient(x,y,0,x,y,r*2.2);grd.addColorStop(0,`rgba(${rgb},${0.25*v})`);grd.addColorStop(1,'rgba(0,0,0,0)');ctx.fillStyle=grd;ctx.beginPath();ctx.arc(x,y,r*2.2,0,Math.PI*2);ctx.fill();ctx.beginPath();ctx.arc(x,y,r,0,Math.PI*2);ctx.fillStyle=`rgba(${rgb},${0.15+v*0.85})`;ctx.fill();ctx.strokeStyle=`rgba(${rgb},0.8)`;ctx.lineWidth=1;ctx.stroke();if(r>=9){ctx.fillStyle='rgba(255,255,255,0.9)';ctx.font=`bold ${Math.max(6,r*0.55)}px Courier New`;ctx.textAlign='center';ctx.textBaseline='middle';ctx.fillText(v.toFixed(2),x,y);}ctx.fillStyle=`rgba(${rgb},0.6)`;ctx.font=`${Math.max(6,r*0.5)}px Courier New`;ctx.textAlign='center';ctx.textBaseline='top';ctx.fillText(label,x,y+r+2);}
function drawNN(){const ctx=cvNN.getContext('2d');const w=cvNN.width,h=cvNN.height;ctx.fillStyle='#080d18';ctx.fillRect(0,0,w,h);const xP=w*0.18,xA=w*0.58,xW=w*0.88;const topG=(i)=>h*0.08+i*(h*0.42/9);const botG=(i)=>h*0.52+i*(h*0.42/9);const yAL=h*0.25,yAR=h*0.72;const rP=Math.min(9,w/28),rA=Math.min(16,w/18),rW=Math.min(14,w/20);for(let i=0;i<N_PERCEP;i++){const y=topG(i)+rP,s=percepL[i];ctx.beginPath();ctx.strokeStyle=`rgba(0,255,224,${0.06+s*0.5})`;ctx.lineWidth=0.5+s*2;ctx.moveTo(xP+rP,y);ctx.lineTo(xA,yAL);ctx.stroke();}for(let i=0;i<N_PERCEP;i++){const y=botG(i)+rP,s=percepR[i];ctx.beginPath();ctx.strokeStyle=`rgba(0,255,150,${0.06+s*0.5})`;ctx.lineWidth=0.5+s*2;ctx.moveTo(xP+rP,y);ctx.lineTo(xA,yAR);ctx.stroke();}if(acumL>0.1||acumR>0.1){ctx.beginPath();ctx.strokeStyle=`rgba(255,60,80,${0.3+Math.abs(acumL-acumR)*0.5})`;ctx.lineWidth=1.5;ctx.setLineDash([3,3]);ctx.moveTo(xA,yAL);ctx.lineTo(xA,yAR);ctx.stroke();ctx.setLineDash([]);}[[yAL,yAL,acumL,wtaL,'#00ffe0'],[yAR,yAR,acumR,wtaR,'#00ff96']].forEach(([ya,yw,a,wt,col])=>{const s=Math.max(a,wt),rgb=col==='#00ffe0'?'0,255,224':'0,255,150';ctx.beginPath();ctx.strokeStyle=`rgba(${rgb},${0.1+s*0.7})`;ctx.lineWidth=1+s*2;ctx.moveTo(xA+rA,ya);ctx.lineTo(xW-rW,yw);ctx.stroke();});for(let i=0;i<N_PERCEP;i++)drawNeuron(ctx,xP,topG(i)+rP,rP,percepL[i],'#00ffe0',`t${i+1}`);for(let i=0;i<N_PERCEP;i++)drawNeuron(ctx,xP,botG(i)+rP,rP,percepR[i],'#00ff96',`t${i+1}`);drawNeuron(ctx,xA,yAL,rA,acumL,'#00ffe0','SL');drawNeuron(ctx,xA,yAR,rA,acumR,'#00ff96','SR');drawNeuron(ctx,xW,yAL,rW,wtaL,wtaL>wtaR?'#ffc800':'#304060','WL');drawNeuron(ctx,xW,yAR,rW,wtaR,wtaR>wtaL?'#ffc800':'#304060','WR');ctx.font='bold 8px Courier New';ctx.textAlign='center';ctx.textBaseline='bottom';ctx.fillStyle='#00ffe0';ctx.fillText('PERCEP',xP,h-2);ctx.fillStyle='#ffc800';ctx.fillText('S ACUM',xA,h-2);ctx.fillStyle='#ff9000';ctx.fillText('WTA',xW,h-2);}
let robotAngle=0,wheelRot=0,animT=0,robotState='idle';
function drawRobot(){const ctx=cvRobot.getContext('2d');const w=cvRobot.width,h=cvRobot.height;ctx.fillStyle='#0a0f1e';ctx.fillRect(0,0,w,h);ctx.strokeStyle='rgba(25,40,70,0.5)';ctx.lineWidth=1;for(let x=0;x<w;x+=28){ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,h);ctx.stroke();}for(let y=0;y<h;y+=28){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke();}const cx=w/2,cy=h/2;animT+=0.07;const al=100+80*Math.abs(Math.sin(animT*2));if(robotState==='forward'){ctx.strokeStyle=`rgba(255,200,0,${al/255})`;ctx.lineWidth=3;[-14,0,14].forEach(ox=>{ctx.beginPath();ctx.moveTo(cx+ox,cy-85);ctx.lineTo(cx+ox,cy-58);ctx.stroke();});arrowHead(ctx,cx,cy-85,0,'rgba(255,200,0,0.85)');}else if(robotState==='left'){ctx.strokeStyle=`rgba(0,255,224,${al/255})`;ctx.lineWidth=3;ctx.beginPath();ctx.arc(cx,cy,68,Math.PI*0.55,Math.PI*1.1);ctx.stroke();arrowHead(ctx,cx-48,cy-38,-42,'rgba(0,255,224,0.85)');}else if(robotState==='right'){ctx.strokeStyle=`rgba(0,255,150,${al/255})`;ctx.lineWidth=3;ctx.beginPath();ctx.arc(cx,cy,68,Math.PI*(-0.1),Math.PI*(-0.55));ctx.stroke();arrowHead(ctx,cx+48,cy-38,42,'rgba(0,255,150,0.85)');}ctx.save();ctx.translate(cx,cy);ctx.rotate(robotAngle*Math.PI/180);const bw=50,bh=68;ctx.fillStyle='rgba(0,0,0,0.35)';rrect(ctx,-bw/2+3,-bh/2+3,bw,bh,7);ctx.fill();const g=ctx.createLinearGradient(-bw/2,-bh/2,bw/2,bh/2);g.addColorStop(0,'#304070');g.addColorStop(0.5,'#1e3058');g.addColorStop(1,'#122040');ctx.fillStyle=g;ctx.strokeStyle='rgba(70,110,200,0.8)';ctx.lineWidth=2;rrect(ctx,-bw/2,-bh/2,bw,bh,7);ctx.fill();ctx.stroke();ctx.fillStyle='#00ffe0';ctx.beginPath();ctx.moveTo(0,-bh/2-11);ctx.lineTo(-7,-bh/2+2);ctx.lineTo(7,-bh/2+2);ctx.closePath();ctx.fill();ctx.fillStyle='#243c80';ctx.strokeStyle='rgba(30,100,255,0.7)';ctx.lineWidth=1;ctx.beginPath();ctx.arc(0,0,15,0,Math.PI*2);ctx.fill();ctx.stroke();ctx.strokeStyle='rgba(0,255,224,0.5)';ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(-10,0);ctx.lineTo(10,0);ctx.moveTo(0,-10);ctx.lineTo(0,10);ctx.stroke();wheel(ctx,-bw/2-10,-13,wtaL);wheel(ctx,bw/2-2,-13,wtaR);ctx.restore();}
function wheel(ctx,x,y,spd){const c=spd>0.3?'#00cc60':'#2a3c60';ctx.fillStyle=c;rrect(ctx,x,y,12,26,3);ctx.fill();ctx.strokeStyle='rgba(0,0,0,0.5)';ctx.lineWidth=2;for(let i=0;i<3;i++){const ry=y+((i+Math.floor(wheelRot/22))%3)*(26/3)+4;ctx.beginPath();ctx.moveTo(x+2,ry);ctx.lineTo(x+10,ry);ctx.stroke();}}
function arrowHead(ctx,x,y,ang,col){ctx.save();ctx.translate(x,y);ctx.rotate(ang*Math.PI/180);ctx.fillStyle=col;ctx.beginPath();ctx.moveTo(0,-10);ctx.lineTo(-6,5);ctx.lineTo(6,5);ctx.closePath();ctx.fill();ctx.restore();}
function rrect(ctx,x,y,w,h,r){ctx.beginPath();ctx.moveTo(x+r,y);ctx.lineTo(x+w-r,y);ctx.arcTo(x+w,y,x+w,y+r,r);ctx.lineTo(x+w,y+h-r);ctx.arcTo(x+w,y+h,x+w-r,y+h,r);ctx.lineTo(x+r,y+h);ctx.arcTo(x,y+h,x,y+h-r,r);ctx.lineTo(x,y+r);ctx.arcTo(x,y,x+r,y,r);ctx.closePath();}
const DEC={idle:{txt:'STANDBY',col:'#304060',rs:'● STANDBY',rc:'#304060'},left:{txt:'IZQ GANA',col:'#00ffe0',rs:'GIRANDO IZQ',rc:'#00ffe0'},right:{txt:'DER GANA',col:'#00ff96',rs:'GIRANDO DER',rc:'#00ff96'},forward:{txt:'EMPATE',col:'#ffc800',rs:'AVANZANDO',rc:'#ffc800'}};
function actualizarDecision(){const haySenal=decayL>0.08||decayR>0.08;if(!haySenal){robotState='idle';}else if(wtaL<0.05&&wtaR<0.05){robotState=(acumL>0.2&&acumR>0.2)?'forward':'idle';}else if(wtaL>=wtaR){robotState='left';}else{robotState='right';}const d=DEC[robotState];const dtxt=document.getElementById('decisionText');dtxt.textContent=d.txt;dtxt.style.color=d.col;dtxt.style.textShadow=robotState!=='idle'?`0 0 12px ${d.col}88`:'none';document.getElementById('dbarL').style.width=(acumL*100)+'%';document.getElementById('dbarR').style.width=(acumR*100)+'%';const delta=Math.abs(acumL-acumR);document.getElementById('dbarD').style.width=(delta*100)+'%';document.getElementById('dvalL').textContent=acumL.toFixed(2);document.getElementById('dvalR').textContent=acumR.toFixed(2);document.getElementById('dvalD').textContent=delta.toFixed(2);const rs=document.getElementById('robotState');rs.textContent=d.rs;rs.style.color=d.rc;if(robotState==='left'){robotAngle-=2.2;wheelRot+=3;}else if(robotState==='right'){robotAngle+=2.2;wheelRot+=3;}else if(robotState==='forward'){wheelRot+=4;}}
let lastCmd='';
async function enviarCarrito(cmd){if(cmd===lastCmd)return;lastCmd=cmd;const t0=Date.now();try{await fetch('/'+cmd,{cache:'no-store',signal:AbortSignal.timeout(3000)});document.getElementById('pingBadge').textContent='PING '+(Date.now()-t0)+' ms';}catch(e){document.getElementById('pingBadge').textContent='PING ERR';lastCmd='';}}
let flowStep=0;
function updateFlow(on){document.querySelectorAll('.flow-item').forEach((el,i)=>el.classList.toggle('active',on&&i<=flowStep));if(on)flowStep=(flowStep+1)%7;else flowStep=0;}
setInterval(()=>{if(activeL)decayL=Math.min(1,decayL+0.06);else decayL=Math.max(0,decayL*0.90);if(activeR)decayR=Math.min(1,decayR+0.06);else decayR=Math.max(0,decayR*0.90);const sL=simEMG(activeL,decayL),sR=simEMG(activeR,decayR);const eL=decayL*0.88,eR=decayR*0.88;document.getElementById('valL').textContent=eL.toFixed(2);document.getElementById('valR').textContent=eR.toFixed(2);document.getElementById('barL').style.width=(eL*100)+'%';document.getElementById('barR').style.width=(eR*100)+'%';const rL=Math.abs(sL),rR=Math.abs(sR);filtPL=ALPHA*rL+(1-ALPHA)*filtPL;filtPR=ALPHA*rR+(1-ALPHA)*filtPR;rawLB.push(sL);rawLB.shift();rawRB.push(sR);rawRB.shift();rectLB.push(rL);rectLB.shift();rectRB.push(rR);rectRB.shift();filtLB.push(filtPL);filtLB.shift();filtRB.push(filtPR);filtRB.shift();forwardRed(filtPL,filtPR);drawSig(cvRaw,rawLB,rawRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');drawSig(cvRect,rectLB,rectRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');drawSig(cvFilt,filtLB,filtRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');drawNN();actualizarDecision();drawRobot();updateFlow(decayL>0.08||decayR>0.08);const cmd=robotState==='forward'?'adelante':robotState==='left'?'izquierda':robotState==='right'?'derecha':'stop';enviarCarrito(cmd);},50);
window.addEventListener('touchmove',e=>e.preventDefault(),{passive:false});
</script></body></html>
)rawliteral";


// ═══════════════════════════════════════════════════════════
// PÁGINA 3 — /emg → NEUROCONTROL CON DATASET UCI REAL
// Subject 1 · Aggressive · Pulling · CH1=R-Bícep CH3=L-Bícep
// ═══════════════════════════════════════════════════════════
const char PAGINA_EMG[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="es"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>EMG DATASET // PULLING</title>
<style>
@import url('https://fonts.googleapis.com/css2?family=Space+Mono:ital,wght@0,400;0,700;1,400&family=Orbitron:wght@400;700;900&display=swap');
:root{
  --bg:#04060c;--panel:#080c18;--border:#141e3c;
  --cyan:#00ffe0;--green:#39ff8f;--red:#ff2d55;
  --yellow:#ffd60a;--blue:#1a56ff;--purple:#bf5af2;
  --dim:#2a3a5a;--text:#c0cce8;
  --glow-c:0 0 16px #00ffe055,0 0 48px #00ffe018;
  --glow-g:0 0 16px #39ff8f55,0 0 48px #39ff8f18;
  --glow-r:0 0 16px #ff2d5555;
  --glow-y:0 0 16px #ffd60a55;
}
*{box-sizing:border-box;margin:0;padding:0;font-family:'Space Mono',monospace;}
html,body{background:var(--bg);color:var(--text);min-height:100vh;overflow-x:hidden;}

/* ─── SCANLINE OVERLAY ─── */
body::before{content:'';position:fixed;inset:0;background:repeating-linear-gradient(0deg,transparent,transparent 3px,rgba(0,255,224,0.008) 3px,rgba(0,255,224,0.008) 4px);pointer-events:none;z-index:200;}
body::after{content:'';position:fixed;inset:0;background-image:linear-gradient(rgba(0,255,224,0.025) 1px,transparent 1px),linear-gradient(90deg,rgba(0,255,224,0.025) 1px,transparent 1px);background-size:36px 36px;pointer-events:none;z-index:0;}

/* ─── HEADER ─── */
.header{position:relative;z-index:10;display:flex;align-items:center;justify-content:space-between;padding:14px 22px;border-bottom:1px solid var(--border);background:rgba(8,12,24,0.97);backdrop-filter:blur(8px);}
.header-left{display:flex;flex-direction:column;gap:2px;}
.header-title{font-family:'Orbitron',monospace;font-size:clamp(13px,2.5vw,18px);font-weight:900;letter-spacing:5px;color:var(--cyan);text-shadow:var(--glow-c);}
.header-sub{font-size:8px;color:var(--dim);letter-spacing:3px;margin-top:1px;}
.header-right{display:flex;align-items:center;gap:12px;}
.back-link{color:var(--dim);text-decoration:none;font-size:9px;letter-spacing:2px;border:1px solid var(--border);padding:6px 12px;border-radius:4px;transition:all 0.2s;}
.back-link:hover{color:var(--cyan);border-color:var(--cyan);}
.dataset-badge{background:rgba(191,90,242,0.12);border:1px solid rgba(191,90,242,0.35);color:var(--purple);font-size:8px;letter-spacing:2px;padding:4px 10px;border-radius:3px;}

/* ─── FLOW BAR ─── */
.flow-bar{position:relative;z-index:10;display:flex;align-items:center;justify-content:center;gap:8px;padding:7px 16px;background:rgba(6,9,18,0.95);border-bottom:1px solid var(--border);font-size:9px;letter-spacing:1.5px;flex-wrap:wrap;}
.flow-item{color:var(--dim);transition:all 0.3s;}
.flow-item.active{color:var(--cyan);text-shadow:var(--glow-c);}
.flow-arrow{color:#1a2840;}

/* ─── MAIN GRID ─── */
.main{position:relative;z-index:10;display:grid;grid-template-columns:1fr 1fr 1fr;gap:10px;padding:12px 14px;max-width:1500px;margin:0 auto;}
@media(max-width:960px){.main{grid-template-columns:1fr 1fr;}}
@media(max-width:620px){.main{grid-template-columns:1fr;}}

/* ─── PANELS ─── */
.panel{background:var(--panel);border:1px solid var(--border);border-radius:10px;overflow:hidden;position:relative;}
.panel::before{content:'';position:absolute;top:-1px;left:18%;right:18%;height:1px;background:linear-gradient(90deg,transparent,var(--cyan),transparent);opacity:0.4;}
.panel-header{padding:9px 14px 7px;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid var(--border);}
.panel-title{font-size:9px;letter-spacing:3px;color:var(--cyan);font-weight:700;font-family:'Orbitron',monospace;}
.panel-sub{font-size:7.5px;color:var(--dim);letter-spacing:1.5px;}
.panel-body{padding:12px;}
.span2{grid-column:span 2;}
@media(max-width:620px){.span2{grid-column:span 1;}}

/* ─── DATASET INFO CARD ─── */
.dataset-info{background:rgba(191,90,242,0.06);border:1px solid rgba(191,90,242,0.2);border-radius:8px;padding:12px;margin-bottom:10px;}
.dataset-info-title{font-size:8px;color:var(--purple);letter-spacing:3px;margin-bottom:8px;font-family:'Orbitron',monospace;}
.dataset-grid{display:grid;grid-template-columns:1fr 1fr;gap:6px;}
.dataset-field{font-size:8px;}
.dataset-field .lbl{color:var(--dim);letter-spacing:1px;}
.dataset-field .val{color:var(--text);letter-spacing:0.5px;margin-top:1px;}
.dataset-field .val.hl{color:var(--cyan);}
.dataset-field .val.hl-g{color:var(--green);}
.dataset-field .val.hl-p{color:var(--purple);}

/* ─── BICEP ANIMATION AREA ─── */
.bicep-row{display:flex;justify-content:center;gap:20px;padding:8px 6px 6px;position:relative;}
.bicep-wrap{display:flex;flex-direction:column;align-items:center;gap:6px;flex:1;max-width:155px;}
.bicep-label{font-size:8px;letter-spacing:2.5px;font-weight:700;}
.bicep-label.L{color:var(--cyan);}
.bicep-label.R{color:var(--green);}
.bicep-svg-wrap{width:90px;height:90px;position:relative;}
.bicep-svg-wrap svg{width:100%;height:100%;}
.bicep-activation-ring{stroke-dasharray:220;stroke-dashoffset:220;transition:stroke-dashoffset 0.1s linear;}

/* Toggle lever */
.lever-slot{width:34px;height:88px;background:#04060e;border-radius:17px;border:2px solid var(--border);position:relative;cursor:pointer;overflow:visible;transition:border-color 0.2s,box-shadow 0.2s;}
.lever-slot.L.active{border-color:var(--cyan);box-shadow:0 0 14px rgba(0,255,224,0.4);}
.lever-slot.R.active{border-color:var(--green);box-shadow:0 0 14px rgba(57,255,143,0.4);}
.lever-track{position:absolute;left:50%;width:2px;transform:translateX(-50%);top:16px;bottom:16px;background:var(--border);border-radius:1px;transition:background 0.2s;}
.lever-slot.L.active .lever-track{background:var(--cyan);}
.lever-slot.R.active .lever-track{background:var(--green);}
.lever-handle{width:30px;height:30px;border-radius:50%;position:absolute;left:50%;transform:translateX(-50%);transition:top 0.25s ease,box-shadow 0.25s;z-index:2;}
.lever-handle.L{background:radial-gradient(circle at 40% 35%,#00ffe0,#008870);}
.lever-handle.R{background:radial-gradient(circle at 40% 35%,#39ff8f,#009b55);}
.lever-handle.L.active{box-shadow:0 0 20px rgba(0,255,224,0.9);}
.lever-handle.R.active{box-shadow:0 0 20px rgba(57,255,143,0.9);}
.lever-status{font-size:8px;font-weight:700;letter-spacing:2px;transition:color 0.2s;}
.lever-status.L{color:var(--cyan);}
.lever-status.R{color:var(--green);}
.lever-bar-wrap{width:80px;height:5px;background:#060a14;border-radius:3px;border:1px solid var(--border);}
.lever-bar{height:100%;border-radius:3px;width:0%;transition:width 0.06s;}
.lever-bar.L{background:var(--cyan);}
.lever-bar.R{background:var(--green);}
.lever-val{font-size:11px;font-weight:700;letter-spacing:1px;min-width:38px;text-align:center;}
.lever-val.L{color:var(--cyan);}
.lever-val.R{color:var(--green);}
.lever-hint{font-size:7.5px;color:var(--dim);letter-spacing:1px;text-align:center;}

/* EMG canvas */
.emg-canvas{width:100%;display:block;background:#030508;border-radius:4px;}
.sig-legend{display:flex;justify-content:space-between;font-size:7.5px;color:var(--dim);margin-top:3px;letter-spacing:1.5px;}

/* Neural network canvas */
.nn-canvas{width:100%;display:block;}

/* Decision panel */
.decision-box{text-align:center;padding:12px 8px;}
.decision-label{font-size:8px;letter-spacing:3px;color:var(--dim);margin-bottom:5px;font-family:'Orbitron',monospace;}
.decision-value{font-size:clamp(14px,3vw,24px);font-weight:700;letter-spacing:4px;margin-bottom:10px;min-height:32px;transition:color 0.3s;font-family:'Orbitron',monospace;}
.decision-bars{display:flex;flex-direction:column;gap:5px;}
.dbar-row{display:flex;align-items:center;gap:8px;font-size:8.5px;}
.dbar-name{width:52px;letter-spacing:1px;}
.dbar-track{flex:1;height:7px;background:#06090f;border-radius:4px;border:1px solid var(--border);}
.dbar-fill{height:100%;border-radius:4px;width:0%;transition:width 0.2s;}
.dbar-val{width:34px;text-align:right;color:var(--dim);}
.ping-badge{font-size:7.5px;padding:3px 9px;border-radius:3px;background:rgba(0,255,224,0.08);color:var(--cyan);border:1px solid rgba(0,255,224,0.2);letter-spacing:1px;}

/* Robot */
.robot-canvas{width:100%;display:block;}
.robot-state{text-align:center;font-size:9px;letter-spacing:3px;padding:6px;border-top:1px solid var(--border);transition:color 0.3s;}

/* ─── DATASET FOOTNOTE ─── */
.footnote{position:relative;z-index:10;padding:8px 16px;border-top:1px solid var(--border);font-size:8px;color:var(--dim);letter-spacing:1.5px;display:flex;gap:20px;flex-wrap:wrap;background:rgba(6,9,18,0.9);}
.footnote span{display:flex;align-items:center;gap:5px;}
.footnote a{color:var(--purple);text-decoration:none;}
.footnote a:hover{text-decoration:underline;}

/* ─── PLAYBACK BADGE ─── */
.play-badge{display:inline-flex;align-items:center;gap:5px;font-size:7.5px;letter-spacing:1.5px;padding:3px 8px;border-radius:3px;background:rgba(255,214,10,0.08);border:1px solid rgba(255,214,10,0.25);color:var(--yellow);}
.play-dot{width:6px;height:6px;border-radius:50%;background:var(--yellow);animation:blink 1s steps(1,end) infinite;}
@keyframes blink{0%,100%{opacity:1;}50%{opacity:0;}}

/* ─── NORM INFO ─── */
.norm-info{background:rgba(255,214,10,0.05);border:1px solid rgba(255,214,10,0.15);border-radius:5px;padding:7px 10px;font-size:8px;letter-spacing:1px;color:var(--dim);margin-top:8px;}
.norm-info strong{color:var(--yellow);}

/* ─── MUSCLE CHANNEL TAGS ─── */
.ch-tag{display:inline-block;padding:1px 6px;border-radius:3px;font-size:7px;letter-spacing:1.5px;font-weight:700;}
.ch-tag.R{background:rgba(57,255,143,0.12);color:var(--green);border:1px solid rgba(57,255,143,0.3);}
.ch-tag.L{background:rgba(0,255,224,0.12);color:var(--cyan);border:1px solid rgba(0,255,224,0.3);}

/* ─── CONTRACTION METER ─── */
.contraction-meter{display:flex;gap:6px;margin-top:6px;align-items:center;font-size:8px;color:var(--dim);letter-spacing:1px;}
.c-meter-bar{flex:1;height:8px;background:#06090f;border-radius:4px;overflow:hidden;border:1px solid var(--border);}
.c-meter-fill{height:100%;border-radius:4px;transition:width 0.08s;}

/* ─── WAVEFORM STATS ─── */
.wave-stats{display:flex;gap:8px;margin-top:6px;flex-wrap:wrap;}
.wstat{flex:1;min-width:60px;background:#060a14;border:1px solid var(--border);border-radius:5px;padding:5px 7px;}
.wstat-lbl{font-size:7px;color:var(--dim);letter-spacing:1.5px;}
.wstat-val{font-size:11px;font-weight:700;letter-spacing:1px;margin-top:2px;}

/* ─── REPLAY PROGRESS ─── */
.replay-bar{height:3px;background:var(--border);border-radius:2px;margin-top:8px;overflow:hidden;}
.replay-fill{height:100%;background:linear-gradient(90deg,var(--cyan),var(--purple));width:0%;transition:width 0.05s linear;}

/* ─── BICEP SVG STYLES ─── */
.muscle-fiber{transition:d 0.08s ease;}
</style>
</head><body>

<div class="header">
  <div class="header-left">
    <div class="header-title">EMG · DATASET</div>
    <div class="header-sub">// UCI EMG Physical Actions · Subject 1 · Aggressive · Pulling</div>
  </div>
  <div class="header-right">
    <div class="dataset-badge">UCI REPOSITORY</div>
    <div class="play-badge"><div class="play-dot"></div><span id="playStatus">CARGANDO</span></div>
    <a class="back-link" href="/">← CONTROL</a>
    <a class="back-link" href="/neuro">→ NEURO</a>
  </div>
</div>

<div class="flow-bar">
  <span class="flow-item" id="fi0">📁 DATASET</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi1">⊞ CH1/CH3</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi2">∿ RECTIF</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi3">◈ P90-NORM</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi4">○×9 PERCEP</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi5">⚔ WTA</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi6">🤖 CARRITO</span>
</div>

<div class="main">

  <!-- PANEL 1: EMG INPUT + DATASET INFO + BICEPS -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">EMG INPUT</span>
      <span class="panel-sub">dataset real · señal raw</span>
    </div>
    <div class="panel-body" style="padding:8px;">
      <!-- Dataset Info -->
      <div class="dataset-info">
        <div class="dataset-info-title">▶ FUENTE DE DATOS</div>
        <div class="dataset-grid">
          <div class="dataset-field"><div class="lbl">DATASET</div><div class="val hl-p">EMG Physical Actions</div></div>
          <div class="dataset-field"><div class="lbl">FUENTE</div><div class="val"><a href="https://archive.ics.uci.edu/dataset/213/emg+physical+action+data+set" target="_blank" style="color:var(--purple);text-decoration:none;">UCI Repository</a></div></div>
          <div class="dataset-field"><div class="lbl">SUJETO</div><div class="val hl">Subject 1 · Masculino · 25-30a</div></div>
          <div class="dataset-field"><div class="lbl">CLASE</div><div class="val hl-g">AGGRESSIVE · PULLING</div></div>
          <div class="dataset-field"><div class="lbl">CANAL ACTIVO</div><div class="val"><span class="ch-tag L">CH1 R-BIC</span> <span class="ch-tag R">CH3 L-BIC</span></div></div>
          <div class="dataset-field"><div class="lbl">RESOLUCIÓN</div><div class="val">±4000 ADU · 16-bit</div></div>
          <div class="dataset-field"><div class="lbl">EQUIPO</div><div class="val hl-p">Delsys EMG · Essex Univ.</div></div>
          <div class="dataset-field"><div class="lbl">NORMALIZ.</div><div class="val hl">P90 · Window-RMS</div></div>
        </div>
        <div class="norm-info" style="margin-top:8px;">
          <strong>Normalización P90:</strong> El umbral de activación se calibra al percentil 90 de la envolvente RMS del segmento. Esto garantiza contraste claro entre reposo y contracción activa, evitando que ruido de fondo sature la clasificación WTA.
        </div>
      </div>

      <!-- Bicep animations + levers -->
      <div class="bicep-row">
        <div class="bicep-wrap">
          <div class="bicep-label L">BÍCEP IZQ <span class="ch-tag L">CH1</span></div>
          <div class="bicep-svg-wrap">
            <svg id="svgBicepL" viewBox="0 0 90 90" fill="none" xmlns="http://www.w3.org/2000/svg">
              <!-- Arm silhouette -->
              <g id="armL">
                <!-- Upper arm -->
                <path id="upperArmL" d="M30,75 Q20,55 25,35 Q27,25 35,20 Q43,16 50,20 Q58,24 60,34 Q65,54 56,74 Z" fill="#0c1828" stroke="rgba(0,255,224,0.25)" stroke-width="1"/>
                <!-- Bicep muscle body -->
                <path id="bicepBodyL" d="M33,68 Q23,50 27,32 Q30,22 43,19 Q56,18 58,32 Q62,50 53,68 Z" fill="rgba(0,255,224,0.08)" stroke="rgba(0,255,224,0.3)" stroke-width="1.2"/>
                <!-- Muscle fibers -->
                <line id="fL1" x1="36" y1="28" x2="34" y2="65" stroke="rgba(0,255,224,0.18)" stroke-width="1"/>
                <line id="fL2" x1="43" y1="21" x2="42" y2="68" stroke="rgba(0,255,224,0.18)" stroke-width="1"/>
                <line id="fL3" x1="50" y1="22" x2="51" y2="67" stroke="rgba(0,255,224,0.18)" stroke-width="1"/>
                <line id="fL4" x1="56" y1="28" x2="55" y2="64" stroke="rgba(0,255,224,0.18)" stroke-width="1"/>
                <!-- Tendon top -->
                <ellipse cx="43" cy="17" rx="5" ry="3" fill="rgba(0,255,224,0.2)" stroke="rgba(0,255,224,0.4)" stroke-width="0.8"/>
                <!-- Tendon bottom -->
                <ellipse cx="43" cy="73" rx="4" ry="2.5" fill="rgba(0,255,224,0.2)" stroke="rgba(0,255,224,0.4)" stroke-width="0.8"/>
                <!-- Activation ring -->
                <circle cx="43" cy="44" r="35" stroke="var(--cyan)" stroke-width="2" fill="none" stroke-linecap="round"
                  class="bicep-activation-ring" id="ringL" opacity="0.6"/>
                <!-- Bicep peak indicator -->
                <circle id="peakDotL" cx="43" cy="36" r="4" fill="rgba(0,255,224,0.1)" stroke="rgba(0,255,224,0.4)" stroke-width="1"/>
              </g>
            </svg>
          </div>
          <div class="lever-slot L" id="slotL">
            <div class="lever-track" id="trackL"></div>
            <div class="lever-handle L" id="handleL"></div>
          </div>
          <div class="lever-status L" id="statusL">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar L" id="barL"></div></div>
          <div class="lever-val L" id="valL">0.00</div>
          <div class="lever-hint">click = toggle</div>
        </div>

        <div class="bicep-wrap">
          <div class="bicep-label R">BÍCEP DER <span class="ch-tag R">CH3</span></div>
          <div class="bicep-svg-wrap">
            <svg id="svgBicepR" viewBox="0 0 90 90" fill="none" xmlns="http://www.w3.org/2000/svg">
              <g id="armR" style="transform:scaleX(-1);transform-origin:45px 45px;">
                <path id="upperArmR" d="M30,75 Q20,55 25,35 Q27,25 35,20 Q43,16 50,20 Q58,24 60,34 Q65,54 56,74 Z" fill="#0c1828" stroke="rgba(57,255,143,0.25)" stroke-width="1"/>
                <path id="bicepBodyR" d="M33,68 Q23,50 27,32 Q30,22 43,19 Q56,18 58,32 Q62,50 53,68 Z" fill="rgba(57,255,143,0.08)" stroke="rgba(57,255,143,0.3)" stroke-width="1.2"/>
                <line x1="36" y1="28" x2="34" y2="65" stroke="rgba(57,255,143,0.18)" stroke-width="1"/>
                <line x1="43" y1="21" x2="42" y2="68" stroke="rgba(57,255,143,0.18)" stroke-width="1"/>
                <line x1="50" y1="22" x2="51" y2="67" stroke="rgba(57,255,143,0.18)" stroke-width="1"/>
                <line x1="56" y1="28" x2="55" y2="64" stroke="rgba(57,255,143,0.18)" stroke-width="1"/>
                <ellipse cx="43" cy="17" rx="5" ry="3" fill="rgba(57,255,143,0.2)" stroke="rgba(57,255,143,0.4)" stroke-width="0.8"/>
                <ellipse cx="43" cy="73" rx="4" ry="2.5" fill="rgba(57,255,143,0.2)" stroke="rgba(57,255,143,0.4)" stroke-width="0.8"/>
                <circle cx="43" cy="44" r="35" stroke="var(--green)" stroke-width="2" fill="none" stroke-linecap="round"
                  class="bicep-activation-ring" id="ringR" opacity="0.6"/>
                <circle id="peakDotR" cx="43" cy="36" r="4" fill="rgba(57,255,143,0.1)" stroke="rgba(57,255,143,0.4)" stroke-width="1"/>
              </g>
            </svg>
          </div>
          <div class="lever-slot R" id="slotR">
            <div class="lever-track" id="trackR"></div>
            <div class="lever-handle R" id="handleR"></div>
          </div>
          <div class="lever-status R" id="statusR">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar R" id="barR"></div></div>
          <div class="lever-val R" id="valR">0.00</div>
          <div class="lever-hint">click = toggle</div>
        </div>
      </div>

      <!-- Contraction meters -->
      <div style="font-size:7.5px;color:var(--dim);letter-spacing:1.5px;margin-top:8px;margin-bottom:3px;">CONTRACCIÓN MUSCULAR INSTANTÁNEA</div>
      <div class="contraction-meter">
        <span style="color:var(--cyan);min-width:28px;">IZQ</span>
        <div class="c-meter-bar"><div class="c-meter-fill" id="cMeterL" style="background:var(--cyan);"></div></div>
        <span id="cPctL" style="color:var(--cyan);min-width:36px;text-align:right;">0%</span>
      </div>
      <div class="contraction-meter" style="margin-top:4px;">
        <span style="color:var(--green);min-width:28px;">DER</span>
        <div class="c-meter-bar"><div class="c-meter-fill" id="cMeterR" style="background:var(--green);"></div></div>
        <span id="cPctR" style="color:var(--green);min-width:36px;text-align:right;">0%</span>
      </div>

      <!-- EMG Raw canvas -->
      <canvas class="emg-canvas" id="canvasRaw" height="65" style="margin-top:8px;"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— CH1 R-BIC</span><span>EMG RAW · ADU</span><span style="color:var(--green)">— CH3 L-BIC</span></div>

      <!-- Replay progress -->
      <div class="replay-bar"><div class="replay-fill" id="replayFill"></div></div>
      <div style="display:flex;justify-content:space-between;font-size:7px;color:var(--dim);margin-top:3px;letter-spacing:1px;">
        <span>REPRODUCCIÓN SEÑAL</span><span id="replaySampleInfo">-- / 600 muestras</span>
      </div>
    </div>
  </div>

  <!-- PANEL 2: SEÑAL PROCESADA + STATS -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">DSP · PROCESADO</span>
      <span class="panel-sub">rectif · P90-norm · low-pass</span>
    </div>
    <div class="panel-body" style="padding:8px;">

      <!-- Wave stats row -->
      <div class="wave-stats" style="margin-bottom:8px;">
        <div class="wstat">
          <div class="wstat-lbl">RMS IZQ</div>
          <div class="wstat-val" id="rmsL" style="color:var(--cyan);">0.00</div>
        </div>
        <div class="wstat">
          <div class="wstat-lbl">RMS DER</div>
          <div class="wstat-val" id="rmsR" style="color:var(--green);">0.00</div>
        </div>
        <div class="wstat">
          <div class="wstat-lbl">P90 IZQ</div>
          <div class="wstat-val" id="p90L" style="color:var(--yellow);">--</div>
        </div>
        <div class="wstat">
          <div class="wstat-lbl">P90 DER</div>
          <div class="wstat-val" id="p90R" style="color:var(--yellow);">--</div>
        </div>
      </div>

      <canvas class="emg-canvas" id="canvasRect" height="68"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ rect.</span><span>ENVOLVENTE RMS</span><span style="color:var(--green)">— DER rect.</span></div>

      <canvas class="emg-canvas" id="canvasFilt" height="68" style="margin-top:6px;"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>LOW-PASS τ · NORM P90</span><span style="color:var(--green)">— DER</span></div>

      <!-- SNR indicator -->
      <div style="display:flex;gap:8px;margin-top:8px;">
        <div class="wstat" style="flex:1;">
          <div class="wstat-lbl">ΔWTA RATIO</div>
          <div class="wstat-val" id="wtaRatio" style="color:var(--yellow);">0.00</div>
        </div>
        <div class="wstat" style="flex:1;">
          <div class="wstat-lbl">SAMPLE #</div>
          <div class="wstat-val" id="sampleIdx" style="color:var(--purple);">000</div>
        </div>
        <div class="wstat" style="flex:1;">
          <div class="wstat-lbl">WINDOW-RMS</div>
          <div class="wstat-val" id="winRms" style="color:var(--text);">W=32</div>
        </div>
      </div>
    </div>
  </div>

  <!-- PANEL 3: RED NEURONAL -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">RED NEURONAL</span>
      <span class="panel-sub">9-percep → Σ → WTA</span>
    </div>
    <div class="panel-body" style="padding:4px;">
      <canvas class="nn-canvas" id="canvasNN" height="230"></canvas>
    </div>
  </div>

  <!-- PANEL 4: DECISIÓN WTA -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">DECISIÓN WTA</span>
      <span class="panel-sub">winner-take-all</span>
    </div>
    <div class="panel-body">
      <div class="decision-box">
        <div class="decision-label">GANADOR</div>
        <div class="decision-value" id="decisionText" style="color:#2a3a5a;">STANDBY</div>
        <div class="decision-bars">
          <div class="dbar-row">
            <span class="dbar-name" style="color:var(--cyan)">Σ IZQ</span>
            <div class="dbar-track"><div class="dbar-fill" id="dbarL" style="background:var(--cyan);"></div></div>
            <span class="dbar-val" id="dvalL">0.00</span>
          </div>
          <div class="dbar-row">
            <span class="dbar-name" style="color:var(--green)">Σ DER</span>
            <div class="dbar-track"><div class="dbar-fill" id="dbarR" style="background:var(--green);"></div></div>
            <span class="dbar-val" id="dvalR">0.00</span>
          </div>
          <div class="dbar-row">
            <span class="dbar-name" style="color:var(--yellow)">ΔWTA</span>
            <div class="dbar-track"><div class="dbar-fill" id="dbarD" style="background:var(--yellow);"></div></div>
            <span class="dbar-val" id="dvalD">0.00</span>
          </div>
        </div>
      </div>
      <div style="text-align:center;margin-top:8px;">
        <span class="ping-badge" id="pingBadge">PING -- ms</span>
      </div>
    </div>
  </div>

  <!-- PANEL 5: ROBOT -->
  <div class="panel span2">
    <div class="panel-header">
      <span class="panel-title">ROBOT DIFERENCIAL</span>
      <span class="panel-sub">vista superior · tiempo real · señal UCI-EMG</span>
    </div>
    <canvas class="robot-canvas" id="canvasRobot" height="175"></canvas>
    <div class="robot-state" id="robotState" style="color:var(--dim);">● STANDBY</div>
  </div>

</div>

<!-- FOOTNOTE -->
<div class="footnote">
  <span>📂 <a href="https://archive.ics.uci.edu/dataset/213/emg+physical+action+data+set" target="_blank">UCI EMG Physical Action Data Set</a></span>
  <span>👤 Theo Theodoridis · Univ. of Essex · 2011</span>
  <span>⚡ Delsys EMG · 8 electrodos superficiales</span>
  <span>🧠 Subject 1 · Acción: PULLING · CH1=R-Bícep · CH3=L-Bícep</span>
  <span>📐 ±4000 ADU · Normalización P90-RMS de ventana W=32</span>
</div>

<script>
// ══════════════════════════════════════════════════════════════
// DATOS EMG REALES — Subject 1, Aggressive, Pulling
// CH1 = Right Bicep (col 0),  CH3 = Left Bicep (col 2)
// Muestreados cada 16 pasos del dataset original (~9659 muestras)
// ══════════════════════════════════════════════════════════════
var EMG_CH1=[1045,-4000,-2772,2809,4000,-3750,3624,4000,-3476,4000,-1674,-3246,-2645,-4000,-2110,4000,-3489,-4000,-1790,4000,-4000,1244,-2256,-628,3041,-4000,2,-4000,-1790,3180,472,-4000,74,3326,1376,494,285,86,228,19,105,-77,473,428,-553,828,-18,-1417,1755,1319,606,-637,277,-2517,890,-380,2133,-1495,2809,-1556,334,-92,39,-901,1637,-386,456,-765,1246,-628,-70,4000,-1650,-1937,4000,3780,4000,-4000,-4000,-1984,4000,1507,-3632,4000,-4000,1213,3568,3367,-4000,-4000,2549,-201,3495,-1162,-4000,-3217,4000,-4000,-4000,-2838,1311,4000,-285,117,-284,-371,501,20,142,-665,2158,494,-125,-10,351,-126,465,-1088,-874,1433,762,1016,695,-1016,2068,-155,277,2085,655,-255,35,-45,446,-321,296,-143,660,-97,61,-450,-2761,-4000,-1064,3395,4000,-4000,1832,4000,2084,-4000,4000,4000,3521,-4000,4000,-2971,4000,-1348,197,-1150,1949,4000,-1886,4000,4000,-4000,4000,-4000,430,2208,-3606,4000,-4000,-2174,4000,-2563,725,97,74,146,149,577,27,210,-832,-761,292,-76,-207,14,-490,-421,342,139,-142,33,448,-1162,1515,-262,28,1112,3261,-272,838,4000,-3226,-2727,133,590,-236,211,554,-283,-295,-51,1701,-1039,-4000,-4000,4000,-4000,-4000,4000,4000,4000,-4000,4000,-4000,-1935,-3140,-4000,4000,-1491,-3787,4000,35,-1491,4000,-2741,4000,-4000,-4000,4000,-4000,-2350,4000,-4000,-848,-1105,4000,-2674,4000,-1560,2091,-301,-60,25,68,-17,269,-679,273,-697,-1615,-359,-1479,838,-425,4000,211,100,1189,-305,-1300,204,-453,-957,499,1470,-1039,104,-270,501,249,-124,-250,308,-2607,-3295,2840,4000,-4000,-4000,-3865,-4000,-4000,-2545,-3787,3766,4000,436,-3750,2927,-2739,-3160,296,-4000,-4000,721,-2022,4000,-4000,1486,-4000,603,-1937,-106,240,34,-52,-154,-479,721,204,-368,23,-14,-33,774,-776,-258,1417,194,-714,55,-623,-201,-535,530,-714,386,-586,281,113,-11,76,25,144,-86,-219,528,3818,4000,-873,-3931,-4000,-1390,4000,4000,-4000,4000,4000,-4000,1319,-3565,-4000,4000,-4000,-4000,4000,-4000,1059,4000,-3424,4000,4000,-2228,285,408,28,-286,-112,-146,-51,-908,-423,171,-639,1572,1433,1059,-422,507,1470,-457,851,-224,199,-82,-193,-1039,1106,203,-685,-1345,250,-1324,-1947,-106,707,-351,253,230,-2455,-1935,408,-1581,927,2483,408,3904,-4000,4000,-4000,4000,4000,389,4000,2133,-4000,-4000,72,4000,4000,-4000,2287,-4000,1564,739,-2113,-4000,2536,4000,-1876,2727,3135,3512,-713,1767,-3565,957,281,159,-171,79,-431,51,-124,28,-80,134,2410,-56,1535,3100,-610,-2281,-885,1832,-885,-1096,-3565,-3625,-2741,-3701,-1219,965,-86,-320,-101,-28,564,-270,-148,436,-47,1,308,39,-4000,-2739,-1038,-1978,4000,-4000,-4000,-1849,4000,-2635,-433,625,-3180,-4000,4000,-4000,1347,1051,-4000,-2195,-2971,3511,-2342,-879,4000,-4000,3100,-2896,-311,-553,-756,88,292,-292,55,-119,155,15,-141,-77,-301,674,436,920,-197,994,-255,-1001,502,-163,-1886,259,-315,-90,-1264,-404,565,595,1232,680,-1088,1824,519,577,-498,-1019,1572,408,145,211,1376,-2322,717,214,-2049,4000,37,146,4000,-2377,4000,-3697,4000,-4000,4000,639,-4000,4000,-4000,-45,4000,-4000,4000,-3050,-348,4000,-2192,4000,4000,4000,2211,3912,-632,408,-87,51,123,-50,-87,-140];
var EMG_CH3=[-4000,-2106,4000,-3886,4000,3304,-2820,-4000,4000,-4000,3072,-4000,4000,4000,-4000,436,2356,-4000,-1461,1163,-4000,4000,2421,492,4000,-4000,4000,4000,-4000,4000,4000,-4000,4000,699,2929,-362,831,288,332,-88,-295,226,1574,-1577,-3485,-1491,1489,1379,541,-556,-1732,-1687,-155,-479,-88,-905,3202,1489,-749,-595,2615,-4000,-204,-1476,1192,-3159,2345,2412,-365,4000,1358,-2319,-1671,1088,2669,831,4000,394,-4000,-2641,-843,-4000,-3954,4000,-4000,1509,-2737,-976,4000,-4000,-1718,2289,-4000,4000,-4000,2486,2454,-4000,-3602,4000,-3030,-1646,-2009,467,606,93,459,-898,71,-66,-138,-257,-491,-149,-908,608,-4000,2419,4000,449,-1154,328,-346,-485,130,402,428,112,1568,41,-342,186,-143,-931,-2056,2681,3983,44,-1538,345,3593,-4000,4000,4000,-1847,-3758,497,793,-4000,-4000,-1071,4000,-4000,-4000,-263,4000,-2696,4000,4000,-4000,4000,1485,-4000,4000,-4000,-4000,2030,2941,272,-4000,-4000,736,2474,-188,-1101,903,354,677,-48,-70,284,278,-845,-532,180,-86,80,276,658,223,-155,189,461,-165,149,1192,-269,-139,854,-491,361,1900,1021,-4000,-1147,1489,-1191,2940,2551,-139,-662,889,-4000,-4000,-761,-1143,4000,-3886,4000,-1824,4000,-2342,4000,4000,-558,-1362,1114,-3201,4000,1900,4000,109,-101,2160,1566,4000,-4000,2656,4000,-4000,4000,-4000,-4000,4000,-4000,4000,-4000,-4000,4000,4000,-1231,-2192,373,-515,1965,-637,92,-4,-238,22,497,-411,-2438,1554,502,-306,3183,724,-1939,-190,-497,1630,-602,1021,-2240,-1231,-1475,1436,3202,-2253,-584,-1154,372,4000,229,-78,-776,-1427,-105,-4000,557,3434,-4000,2225,-3046,-3502,4000,3658,-4000,4000,-3327,-3159,-4000,632,-417,4000,4000,-3926,3983,4000,-4000,4000,2225,2160,4000,1119,-4000,771,853,93,-68,14,-243,439,580,-776,56,777,105,-2643,-1646,-1878,1574,-82,34,-1992,-153,-87,2680,-1687,598,93,1368,1314,-922,-68,929,1744,1182,-1406,1156,1744,-553,168,1473,3007,4000,1501,-4000,-3018,4000,-1362,-4000,4000,-4000,4000,2356,-3927,1741,-3799,4000,-2198,-1297,-2723,-4000,-4000,-4000,-1461,813,-220,455,-645,64,71,-269,22,-470,-3266,461,-3461,100,-1878,-1144,263,28,402,-358,22,269,-620,-470,787,-1321,1184,1608,996,567,-1541,-906,311,1827,-2413,48,2533,3119,2746,-4000,-2672,4000,-3871,2537,4000,212,4000,4000,-1321,-4000,736,-4000,-2227,4000,-2629,-4000,-81,-1732,-4000,4000,1761,-558,-4000,3397,4000,-4000,4000,-4000,-4000,4000,-4000,-1541,4000,2929,-2708,372,488,280,-166,-285,104,-51,-26,49,-589,593,-368,-1081,-2026,-637,4000,-938,1422,-213,490,-855,438,2289,777,-564,-310,272,-906,258,671,317,-441,31,-610,-1521,-1732,516,858,-1405,580,4000,4000,-996,-2210,-4000,4000,-3368,-3693,-4000,-2723,4000,4000,-3880,-4000,-3555,179,4000,-4000,4000,1870,-4000,213,677,-4000,-4000,1835,-3628,2746,-2223,-553,-197,-30,1062,-77,108,-80,-152,-76,-1577,-371,749,-543,-4,-3307,317,-567,-302,1150,-330,-2672,2289,246,-1526,1108,-4000,-4000,-4000,-746,-2300,-1619,-441,-91,-234,1032,996,2087,917,4000,-1925,-3485,856,-4000,-1348,-2672,-4000,4000,-4000,-3620,4000,-576,4000,2343,2470,4000,4000,3432,-1072,4000,-3880,-4000,-4000,-18,-4000,-4000,4000,-4000,4000,4000,4000,-4000,478,-696,657,272,476,-206,105,131];

const N_SAMPLES = EMG_CH1.length;
const MAX_ADU = 4000;

// ══════════════════════════════════════════════════════════════
// P90 NORMALIZATION — compute on full dataset
// Window-RMS approach: compute RMS in windows of 32 samples
// Then take P90 of those RMS values → robust normalization ref
// ══════════════════════════════════════════════════════════════
float computeP90RMS(float sig, int win) {
  const rmsVals = [];
  for(let i=0;i<sig.length-win;i+=win){
    let s=0; for(let j=0;j<win;j++) s+=sig[i+j]**2;
    rmsVals.push(Math.sqrt(s/win));
  }
  rmsVals.sort((a,b)=>a-b);
  return rmsVals[Math.floor(0.90*rmsVals.length)];
}

const WIN_RMS = 32;
const P90_CH1 = computeP90RMS(EMG_CH1, WIN_RMS);
const P90_CH3 = computeP90RMS(EMG_CH3, WIN_RMS);

document.getElementById('p90L').textContent = P90_CH1.toFixed(0);
document.getElementById('p90R').textContent = P90_CH3.toFixed(0);
document.getElementById('playStatus').textContent = 'LISTO';

// ══════════════════════════════════════════════════════════════
// RED NEURONAL: 9 percepción × 2 brazos → Σ → WTA
// ══════════════════════════════════════════════════════════════
const TAU   = [0.05,0.10,0.15,0.20,0.25,0.30,0.40,0.55,0.70];
const GAIN  = [2.5, 2.2, 2.0, 1.8, 1.5, 1.2, 1.0, 0.9, 0.8];
const W_PERCEP = [0.16,0.15,0.14,0.13,0.11,0.09,0.08,0.07,0.06];
const N_PERCEP = 9;
const WTA_INHIBICION = 1.5;

let percepL=new Array(N_PERCEP).fill(0), percepR=new Array(N_PERCEP).fill(0);
let acumL=0, acumR=0, wtaL=0, wtaR=0;

function activacionPercep(x,tau,gain){
  if(x<=tau) return 0;
  return Math.min(1,(x-tau)*gain);
}
function calcAcum(arr){
  let s=0;
  for(let i=0;i<N_PERCEP;i++) s+=arr[i]*W_PERCEP[i];
  return 1/(1+Math.exp(-10*(s-0.25)));
}
function forwardRed(fL,fR){
  for(let i=0;i<N_PERCEP;i++){
    percepL[i]=activacionPercep(fL,TAU[i],GAIN[i]);
    percepR[i]=activacionPercep(fR,TAU[i],GAIN[i]);
  }
  acumL=calcAcum(percepL);
  acumR=calcAcum(percepR);
  wtaL=Math.max(0, acumL - WTA_INHIBICION*acumR);
  wtaR=Math.max(0, acumR - WTA_INHIBICION*acumL);
}

// ══════════════════════════════════════════════════════════════
// ESTADO: replay + processing
// ══════════════════════════════════════════════════════════════
let activeL=false, activeR=false;
let samplePosL=0, samplePosR=0;
const BUF=80, ALPHA=0.10;
let rawLB=new Array(BUF).fill(0), rawRB=new Array(BUF).fill(0);
let rectLB=new Array(BUF).fill(0), rectRB=new Array(BUF).fill(0);
let filtLB=new Array(BUF).fill(0), filtRB=new Array(BUF).fill(0);
let filtPL=0, filtPR=0;

// Rolling window RMS buffer (32 samples)
let wRmsL=[], wRmsR=[];

function getEMGSample(channel, pos){
  const arr = channel===0 ? EMG_CH1 : EMG_CH3;
  return arr[pos % N_SAMPLES];
}

function windowRMS(buf){
  if(buf.length===0) return 0;
  let s=0; for(let v of buf) s+=v*v;
  return Math.sqrt(s/buf.length);
}

// ══════════════════════════════════════════════════════════════
// PALANCAS TOGGLE
// ══════════════════════════════════════════════════════════════
function setupLever(slotId, handleId, trackId, statusId, side){
  const slot=document.getElementById(slotId);
  const handle=document.getElementById(handleId);
  const track=document.getElementById(trackId);
  const status=document.getElementById(statusId);
  const MAX_TOP=58, MIN_TOP=0;
  let isOn=false;

  function setOn(on){
    isOn=on;
    handle.style.transition='top 0.25s ease,box-shadow 0.25s';
    handle.style.top=on?MIN_TOP+'px':MAX_TOP+'px';
    slot.classList.toggle('active',on);
    track.classList.toggle('active',on);
    handle.classList.toggle('active',on);
    status.textContent=on?'ON':'OFF';
    if(side==='L'){
      activeL=on;
      if(on){ samplePosL=0; filtPL=0; wRmsL=[]; }  // RESET on each toggle ON
      else  { filtPL=0; }
    } else {
      activeR=on;
      if(on){ samplePosR=0; filtPR=0; wRmsR=[]; }
      else  { filtPR=0; }
    }
  }
  function toggle(e){ e.preventDefault(); e.stopPropagation(); setOn(!isOn); }
  slot.addEventListener('click',toggle);
  handle.addEventListener('click',toggle);
  slot.addEventListener('touchend',toggle,{passive:false});
  handle.addEventListener('touchend',toggle,{passive:false});
  handle.style.top=MAX_TOP+'px';
}

setupLever('slotL','handleL','trackL','statusL','L');
setupLever('slotR','handleR','trackR','statusR','R');

// ══════════════════════════════════════════════════════════════
// CANVASES
// ══════════════════════════════════════════════════════════════
const cvRaw=document.getElementById('canvasRaw');
const cvRect=document.getElementById('canvasRect');
const cvFilt=document.getElementById('canvasFilt');
const cvNN=document.getElementById('canvasNN');
const cvRobot=document.getElementById('canvasRobot');

function resizeAll(){
  [cvRaw,cvRect,cvFilt].forEach(c=>{c.width=c.offsetWidth;});
  cvNN.width=cvNN.offsetWidth; cvRobot.width=cvRobot.offsetWidth;
}
resizeAll(); window.addEventListener('resize',resizeAll);

function drawSig(canvas,dL,dR,cL,cR){
  const ctx=canvas.getContext('2d');
  const w=canvas.width,h=canvas.height;
  ctx.fillStyle='#030508'; ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='rgba(18,32,60,0.7)'; ctx.lineWidth=1;
  for(let i=1;i<4;i++){ctx.beginPath();ctx.moveTo(0,h*i/4);ctx.lineTo(w,h*i/4);ctx.stroke();}
  drawLine(ctx,dL,w,h,cL); drawLine(ctx,dR,w,h,cR);
}
function drawLine(ctx,data,w,h,color){
  ctx.beginPath(); ctx.strokeStyle=color; ctx.lineWidth=1.5;
  const s=w/(data.length-1);
  data.forEach((v,i)=>{const x=i*s,y=h-v*h*0.88-h*0.04; i===0?ctx.moveTo(x,y):ctx.lineTo(x,y);});
  ctx.stroke();
}

// ── Red Neuronal visual ──
function drawNN(){
  const ctx=cvNN.getContext('2d');
  const w=cvNN.width,h=cvNN.height;
  ctx.fillStyle='#06090f'; ctx.fillRect(0,0,w,h);
  const xP=w*0.18, xA=w*0.58, xW=w*0.88;
  const topG=(i)=>h*0.08+i*(h*0.42/9);
  const botG=(i)=>h*0.52+i*(h*0.42/9);
  const yAL=h*0.25, yAR=h*0.72;
  const rP=Math.min(9,w/28), rA=Math.min(16,w/18), rW=Math.min(14,w/20);

  for(let i=0;i<N_PERCEP;i++){
    const y=topG(i)+rP,s=percepL[i];
    ctx.beginPath();ctx.strokeStyle=`rgba(0,255,224,${0.05+s*0.55})`;ctx.lineWidth=0.5+s*2;
    ctx.moveTo(xP+rP,y);ctx.lineTo(xA,yAL);ctx.stroke();
  }
  for(let i=0;i<N_PERCEP;i++){
    const y=botG(i)+rP,s=percepR[i];
    ctx.beginPath();ctx.strokeStyle=`rgba(57,255,143,${0.05+s*0.55})`;ctx.lineWidth=0.5+s*2;
    ctx.moveTo(xP+rP,y);ctx.lineTo(xA,yAR);ctx.stroke();
  }
  if(acumL>0.1||acumR>0.1){
    ctx.beginPath();ctx.strokeStyle=`rgba(255,45,85,${0.3+Math.abs(acumL-acumR)*0.5})`;
    ctx.lineWidth=1.5;ctx.setLineDash([3,3]);
    ctx.moveTo(xA,yAL);ctx.lineTo(xA,yAR);ctx.stroke();ctx.setLineDash([]);
  }
  [[yAL,acumL,wtaL,'#00ffe0'],[yAR,acumR,wtaR,'#39ff8f']].forEach(([ya,a,wt,col])=>{
    const s=Math.max(a,wt),rgb=col==='#00ffe0'?'0,255,224':'57,255,143';
    ctx.beginPath();ctx.strokeStyle=`rgba(${rgb},${0.1+s*0.7})`;ctx.lineWidth=1+s*2;
    ctx.moveTo(xA+rA,ya);ctx.lineTo(xW-rW,ya);ctx.stroke();
  });
  for(let i=0;i<N_PERCEP;i++) drawNeuron(ctx,xP,topG(i)+rP,rP,percepL[i],'#00ffe0',`τ${i+1}`);
  for(let i=0;i<N_PERCEP;i++) drawNeuron(ctx,xP,botG(i)+rP,rP,percepR[i],'#39ff8f',`τ${i+1}`);
  drawNeuron(ctx,xA,yAL,rA,acumL,'#00ffe0','ΣL');
  drawNeuron(ctx,xA,yAR,rA,acumR,'#39ff8f','ΣR');
  drawNeuron(ctx,xW,yAL,rW,wtaL,wtaL>=wtaR?'#ffd60a':'#2a3a5a','WL');
  drawNeuron(ctx,xW,yAR,rW,wtaR,wtaR>wtaL?'#ffd60a':'#2a3a5a','WR');
  ctx.font='bold 8px Space Mono';ctx.textAlign='center';ctx.textBaseline='bottom';
  ctx.fillStyle='#00ffe0';ctx.fillText('PERCEP',xP,h-2);
  ctx.fillStyle='#ffd60a';ctx.fillText('Σ ACUM',xA,h-2);
  ctx.fillStyle='#ff9500';ctx.fillText('WTA',xW,h-2);
  ctx.font='8px Space Mono';ctx.textAlign='left';
  ctx.fillStyle='rgba(0,255,224,0.55)';ctx.fillText('IZQ ×9',2,topG(4));
  ctx.fillStyle='rgba(57,255,143,0.55)';ctx.fillText('DER ×9',2,botG(4));
}
function drawNeuron(ctx,x,y,r,v,baseColor,label){
  const rgb=baseColor==='#00ffe0'?'0,255,224':baseColor==='#39ff8f'?'57,255,143':baseColor==='#ffd60a'?'255,214,10':'42,58,90';
  const grd=ctx.createRadialGradient(x,y,0,x,y,r*2.2);
  grd.addColorStop(0,`rgba(${rgb},${0.3*v})`);grd.addColorStop(1,'rgba(0,0,0,0)');
  ctx.fillStyle=grd;ctx.beginPath();ctx.arc(x,y,r*2.2,0,Math.PI*2);ctx.fill();
  ctx.beginPath();ctx.arc(x,y,r,0,Math.PI*2);
  ctx.fillStyle=`rgba(${rgb},${0.15+v*0.85})`;ctx.fill();
  ctx.strokeStyle=`rgba(${rgb},0.8)`;ctx.lineWidth=1;ctx.stroke();
  if(r>=9){
    ctx.fillStyle='rgba(255,255,255,0.9)';
    ctx.font=`bold ${Math.max(6,r*0.55)}px Space Mono`;
    ctx.textAlign='center';ctx.textBaseline='middle';
    ctx.fillText(v.toFixed(2),x,y);
  }
  ctx.fillStyle=`rgba(${rgb},0.6)`;
  ctx.font=`${Math.max(6,r*0.5)}px Space Mono`;
  ctx.textAlign='center';ctx.textBaseline='top';
  ctx.fillText(label,x,y+r+2);
}

// ── Robot ──
let robotAngle=0, wheelRot=0, animT=0, robotState='idle';

function drawRobot(){
  const ctx=cvRobot.getContext('2d');
  const w=cvRobot.width,h=cvRobot.height;
  ctx.fillStyle='#050810';ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='rgba(18,34,64,0.5)';ctx.lineWidth=1;
  for(let x=0;x<w;x+=28){ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,h);ctx.stroke();}
  for(let y=0;y<h;y+=28){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke();}
  const cx=w/2,cy=h/2;
  animT+=0.07;
  const al=100+80*Math.abs(Math.sin(animT*2));
  if(robotState==='forward'){
    ctx.strokeStyle=`rgba(255,214,10,${al/255})`;ctx.lineWidth=3;
    [-14,0,14].forEach(ox=>{ctx.beginPath();ctx.moveTo(cx+ox,cy-80);ctx.lineTo(cx+ox,cy-55);ctx.stroke();});
    arrowHead(ctx,cx,cy-80,0,'rgba(255,214,10,0.85)');
  }else if(robotState==='left'){
    ctx.strokeStyle=`rgba(0,255,224,${al/255})`;ctx.lineWidth=3;
    ctx.beginPath();ctx.arc(cx,cy,65,Math.PI*0.55,Math.PI*1.1);ctx.stroke();
    arrowHead(ctx,cx-46,cy-36,-42,'rgba(0,255,224,0.85)');
  }else if(robotState==='right'){
    ctx.strokeStyle=`rgba(57,255,143,${al/255})`;ctx.lineWidth=3;
    ctx.beginPath();ctx.arc(cx,cy,65,Math.PI*(-0.1),Math.PI*(-0.55));ctx.stroke();
    arrowHead(ctx,cx+46,cy-36,42,'rgba(57,255,143,0.85)');
  }
  ctx.save();ctx.translate(cx,cy);ctx.rotate(robotAngle*Math.PI/180);
  const bw=50,bh=68;
  ctx.fillStyle='rgba(0,0,0,0.35)';rrect(ctx,-bw/2+3,-bh/2+3,bw,bh,7);ctx.fill();
  const g=ctx.createLinearGradient(-bw/2,-bh/2,bw/2,bh/2);
  g.addColorStop(0,'#243258');g.addColorStop(0.5,'#182248');g.addColorStop(1,'#0e1835');
  ctx.fillStyle=g;ctx.strokeStyle='rgba(60,100,200,0.8)';ctx.lineWidth=2;
  rrect(ctx,-bw/2,-bh/2,bw,bh,7);ctx.fill();ctx.stroke();
  ctx.fillStyle='#00ffe0';
  ctx.beginPath();ctx.moveTo(0,-bh/2-10);ctx.lineTo(-7,-bh/2+2);ctx.lineTo(7,-bh/2+2);ctx.closePath();ctx.fill();
  ctx.fillStyle='#182650';ctx.strokeStyle='rgba(20,90,255,0.7)';ctx.lineWidth=1;
  ctx.beginPath();ctx.arc(0,0,14,0,Math.PI*2);ctx.fill();ctx.stroke();
  ctx.strokeStyle='rgba(0,255,224,0.5)';ctx.lineWidth=1;
  ctx.beginPath();ctx.moveTo(-10,0);ctx.lineTo(10,0);ctx.moveTo(0,-10);ctx.lineTo(0,10);ctx.stroke();
  wheel(ctx,-bw/2-10,-13,wtaL,'#00ffe0');
  wheel(ctx,bw/2-2,-13,wtaR,'#39ff8f');
  ctx.restore();
}
function wheel(ctx,x,y,spd,col){
  const c=spd>0.25?col:'#1e2a44';
  ctx.fillStyle=c;rrect(ctx,x,y,12,26,3);ctx.fill();
  ctx.strokeStyle='rgba(0,0,0,0.5)';ctx.lineWidth=2;
  for(let i=0;i<3;i++){
    const ry=y+((i+Math.floor(wheelRot/22))%3)*(26/3)+4;
    ctx.beginPath();ctx.moveTo(x+2,ry);ctx.lineTo(x+10,ry);ctx.stroke();
  }
}
function arrowHead(ctx,x,y,ang,col){
  ctx.save();ctx.translate(x,y);ctx.rotate(ang*Math.PI/180);
  ctx.fillStyle=col;ctx.beginPath();ctx.moveTo(0,-10);ctx.lineTo(-6,5);ctx.lineTo(6,5);ctx.closePath();ctx.fill();ctx.restore();
}
function rrect(ctx,x,y,w,h,r){
  ctx.beginPath();ctx.moveTo(x+r,y);ctx.lineTo(x+w-r,y);ctx.arcTo(x+w,y,x+w,y+r,r);
  ctx.lineTo(x+w,y+h-r);ctx.arcTo(x+w,y+h,x+w-r,y+h,r);ctx.lineTo(x+r,y+h);
  ctx.arcTo(x,y+h,x,y+h-r,r);ctx.lineTo(x,y+r);ctx.arcTo(x,y,x+r,y,r);ctx.closePath();
}

// ── Decisión ──
const DEC={
  idle:    {txt:'STANDBY',     col:'#2a3a5a',rs:'● STANDBY',    rc:'#2a3a5a'},
  left:    {txt:'IZQ GANA ◀', col:'#00ffe0',rs:'◀ GIRANDO IZQ',rc:'#00ffe0'},
  right:   {txt:'DER GANA ▶', col:'#39ff8f',rs:'▶ GIRANDO DER',rc:'#39ff8f'},
  forward: {txt:'EMPATE ▲',   col:'#ffd60a',rs:'▲ AVANZANDO',  rc:'#ffd60a'},
};

function actualizarDecision(){
  const haySenal=filtPL>0.06||filtPR>0.06;
  if(!haySenal) robotState='idle';
  else if(wtaL<0.04&&wtaR<0.04) robotState=(acumL>0.2&&acumR>0.2)?'forward':'idle';
  else if(wtaL>=wtaR) robotState='left';
  else robotState='right';
  const d=DEC[robotState];
  const dtxt=document.getElementById('decisionText');
  dtxt.textContent=d.txt; dtxt.style.color=d.col;
  dtxt.style.textShadow=robotState!=='idle'?`0 0 14px ${d.col}88`:'none';
  document.getElementById('dbarL').style.width=(acumL*100)+'%';
  document.getElementById('dbarR').style.width=(acumR*100)+'%';
  const delta=Math.abs(acumL-acumR);
  document.getElementById('dbarD').style.width=(delta*100)+'%';
  document.getElementById('dvalL').textContent=acumL.toFixed(2);
  document.getElementById('dvalR').textContent=acumR.toFixed(2);
  document.getElementById('dvalD').textContent=delta.toFixed(2);
  document.getElementById('wtaRatio').textContent=delta.toFixed(2);
  const rs=document.getElementById('robotState');
  rs.textContent=d.rs;rs.style.color=d.rc;
  if(robotState==='left')  {robotAngle-=2.2;wheelRot+=3;}
  else if(robotState==='right') {robotAngle+=2.2;wheelRot+=3;}
  else if(robotState==='forward'){wheelRot+=4;}
}

// ── Bicep SVG animation ──
function updateBicepSVG(side, activation){
  // activation: 0..1
  const ringId = side==='L' ? 'ringL' : 'ringR';
  const ring = document.getElementById(ringId);
  if(!ring) return;
  const CIRC = 220;
  const offset = CIRC*(1-Math.min(1,activation));
  ring.style.strokeDashoffset = offset;
  ring.style.opacity = 0.2 + activation*0.8;
  // Animate bicep body fill intensity
  const bodyId = side==='L' ? 'bicepBodyL' : 'bicepBodyR';
  const body = document.getElementById(bodyId);
  if(body){
    const col = side==='L'
      ? `rgba(0,255,224,${0.04+activation*0.28})`
      : `rgba(57,255,143,${0.04+activation*0.28})`;
    body.setAttribute('fill',col);
    const sc = side==='L'
      ? `rgba(0,255,224,${0.2+activation*0.8})`
      : `rgba(57,255,143,${0.2+activation*0.8})`;
    body.setAttribute('stroke',sc);
  }
  // Bicep peak dot pulse
  const dotId = side==='L' ? 'peakDotL' : 'peakDotR';
  const dot = document.getElementById(dotId);
  if(dot){
    const baseR = 4 + activation*7;
    dot.setAttribute('r', baseR.toFixed(1));
    const col2 = side==='L'
      ? `rgba(0,255,224,${0.1+activation*0.6})`
      : `rgba(57,255,143,${0.1+activation*0.6})`;
    dot.setAttribute('fill',col2);
    // Move peak upward when contracting (peak rises)
    const peakY = 36 - activation*12;
    dot.setAttribute('cy', peakY.toFixed(1));
  }
  // Bulge the bicep body path when contracting
  if(body && activation>0.1){
    const b = activation;
    // Parametric control point: widen the belly
    const belly = 18 + b*10;
    const pathL = `M33,68 Q${23-b*6},${50+b*2} ${27-b*2},${32-b*4} Q30,22 43,${19-b*3} Q56,${18-b*2} ${58+b*2},${32-b*4} Q${62+b*6},${50+b*2} 53,68 Z`;
    body.setAttribute('d', pathL);
  } else if(body){
    body.setAttribute('d','M33,68 Q23,50 27,32 Q30,22 43,19 Q56,18 58,32 Q62,50 53,68 Z');
  }
}

// ── Flow bar ──
let flowStep=0;
function updateFlow(on){
  document.querySelectorAll('.flow-item').forEach((el,i)=>el.classList.toggle('active',on&&i<=flowStep));
  if(on) flowStep=(flowStep+1)%7; else flowStep=0;
}

// ── Carrito real ──
let lastCmd='';
async function enviarCarrito(cmd){
  if(cmd===lastCmd) return;
  lastCmd=cmd;
  const t0=Date.now();
  try{
    await fetch('/'+cmd,{cache:'no-store',signal:AbortSignal.timeout(3000)});
    document.getElementById('pingBadge').textContent='PING '+(Date.now()-t0)+' ms';
  }catch(e){
    document.getElementById('pingBadge').textContent='PING ERR';
    lastCmd='';
  }
}

// ══════════════════════════════════════════════════════════════
// TICK PRINCIPAL — 20 FPS
// ══════════════════════════════════════════════════════════════
let tickCount=0;

setInterval(()=>{
  tickCount++;

  // ── Leer muestra del dataset (o cero si inactivo) ──
  let rawL=0, rawR=0;
  if(activeL){
    rawL = EMG_CH1[samplePosL % N_SAMPLES];
    samplePosL++;
  }
  if(activeR){
    rawR = EMG_CH3[samplePosR % N_SAMPLES];
    samplePosR++;
  }

  // ── Window-RMS buffer ──
  wRmsL.push(Math.abs(rawL)); if(wRmsL.length>WIN_RMS) wRmsL.shift();
  wRmsR.push(Math.abs(rawR)); if(wRmsR.length>WIN_RMS) wRmsR.shift();
  const rmsL = windowRMS(wRmsL);
  const rmsR = windowRMS(wRmsR);

  // ── P90 Normalization ──
  // Clamp to [0,1] using P90 as reference
  const normL = activeL ? Math.min(1, rmsL / P90_CH1) : 0;
  const normR = activeR ? Math.min(1, rmsR / P90_CH3) : 0;

  // ── Low-pass filter (IIR first order) ──
  filtPL = ALPHA * normL + (1-ALPHA) * filtPL;
  filtPR = ALPHA * normR + (1-ALPHA) * filtPR;
  if(!activeL) filtPL = Math.max(0, filtPL*0.85);
  if(!activeR) filtPR = Math.max(0, filtPR*0.85);

  // ── UI Updates ──
  const dispL = filtPL;
  const dispR = filtPR;
  document.getElementById('valL').textContent = dispL.toFixed(2);
  document.getElementById('valR').textContent = dispR.toFixed(2);
  document.getElementById('barL').style.width = (dispL*100)+'%';
  document.getElementById('barR').style.width = (dispR*100)+'%';
  document.getElementById('rmsL').textContent = rmsL.toFixed(0);
  document.getElementById('rmsR').textContent = rmsR.toFixed(0);
  document.getElementById('sampleIdx').textContent = String(activeL?samplePosL:0).padStart(3,'0');
  document.getElementById('winRms').textContent = 'W='+WIN_RMS;

  // Replay progress bar (based on L channel)
  const progPct = activeL ? ((samplePosL % N_SAMPLES)/N_SAMPLES*100) : 0;
  document.getElementById('replayFill').style.width = progPct+'%';
  document.getElementById('replaySampleInfo').textContent = (activeL?samplePosL%N_SAMPLES:0)+' / '+N_SAMPLES+' muestras';
  document.getElementById('playStatus').textContent = (activeL||activeR)?'REPRODUCIENDO':'LISTO';

  // Contraction meters (direct from filtered)
  const pctL = Math.round(dispL*100);
  const pctR = Math.round(dispR*100);
  document.getElementById('cMeterL').style.width = pctL+'%';
  document.getElementById('cMeterR').style.width = pctR+'%';
  document.getElementById('cPctL').textContent = pctL+'%';
  document.getElementById('cPctR').textContent = pctR+'%';

  // ── Raw signal display (scaled to 0..1 for display) ──
  const rawDispL = (rawL / MAX_ADU * 0.5) + 0.5; // bipolar → 0..1
  const rawDispR = (rawR / MAX_ADU * 0.5) + 0.5;
  rawLB.push(rawDispL); rawLB.shift();
  rawRB.push(rawDispR); rawRB.shift();
  rectLB.push(rmsL/MAX_ADU); rectLB.shift();
  rectRB.push(rmsR/MAX_ADU); rectRB.shift();
  filtLB.push(filtPL); filtLB.shift();
  filtRB.push(filtPR); filtRB.shift();

  // ── Draw signals ──
  drawSig(cvRaw, rawLB, rawRB, 'rgba(0,255,224,0.75)','rgba(57,255,143,0.75)');
  drawSig(cvRect, rectLB, rectRB, 'rgba(0,255,224,0.75)','rgba(57,255,143,0.75)');
  drawSig(cvFilt, filtLB, filtRB, 'rgba(0,255,224,0.9)','rgba(57,255,143,0.9)');

  // ── Red neuronal ──
  forwardRed(filtPL, filtPR);
  drawNN();
  actualizarDecision();
  drawRobot();
  updateFlow(dispL>0.06||dispR>0.06);

  // ── Bicep animation ──
  updateBicepSVG('L', dispL);
  updateBicepSVG('R', dispR);

  // ── Comando al carrito ──
  const cmd = robotState==='forward'?'adelante':robotState==='left'?'izquierda':robotState==='right'?'derecha':'stop';
  enviarCarrito(cmd);
}, 50);

// ══════════════════════════════════════════════════════════════
// SORPRESA: Parpadeo de actividad EMG en el título
// Cuando ambos canales están activos → título pulsa en amarillo
// ══════════════════════════════════════════════════════════════
setInterval(()=>{
  const titleEl = document.querySelector('.header-title');
  if(activeL && activeR && filtPL>0.2 && filtPR>0.2){
    titleEl.style.color='var(--yellow)';
    titleEl.style.textShadow='0 0 20px rgba(255,214,10,0.9), 0 0 60px rgba(255,214,10,0.3)';
  } else if(activeL && filtPL>0.15){
    titleEl.style.color='var(--cyan)';
    titleEl.style.textShadow='var(--glow-c)';
  } else if(activeR && filtPR>0.15){
    titleEl.style.color='var(--green)';
    titleEl.style.textShadow='var(--glow-g)';
  } else {
    titleEl.style.color='var(--cyan)';
    titleEl.style.textShadow='var(--glow-c)';
  }
}, 150);

// Touch move prevention
window.addEventListener('touchmove',e=>e.preventDefault(),{passive:false});
</script>
</body></html>

)rawliteral";


// ═══════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════
void setup() {
  delay(2000);
  Serial.begin(115200);
  pinMode(IN1,OUTPUT); pinMode(IN2,OUTPUT);
  pinMode(IN3,OUTPUT); pinMode(IN4,OUTPUT);
  motorStop();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Conectando");
  while(WiFi.status()!=WL_CONNECTED){delay(500);Serial.print(".");}

  // IP fija basada en la gateway
  IPAddress gateway = WiFi.gatewayIP();
  IPAddress subnet  = WiFi.subnetMask();
  IPAddress ipFija(gateway[0], gateway[1], gateway[2], 200);
  IPAddress dns(8,8,8,8);
  WiFi.disconnect(); delay(500);
  WiFi.config(ipFija, gateway, subnet, dns);
  WiFi.begin(ssid, password);
  while(WiFi.status()!=WL_CONNECTED){delay(500);Serial.print(".");}

  Serial.println("\n✓ Conectado!");
  Serial.print("Control:       http://"); Serial.println(WiFi.localIP());
  Serial.print("Neurocontrol:  http://"); Serial.print(WiFi.localIP()); Serial.println("/neuro");
  Serial.print("EMG Dataset:   http://"); Serial.print(WiFi.localIP()); Serial.println("/emg");

  // ── Rutas de páginas ──
  server.on("/", HTTP_GET, [](){
    server.sendHeader("Access-Control-Allow-Origin","*");
    server.send_P(200, "text/html", PAGINA_CONTROL);
  });
  server.on("/neuro", HTTP_GET, [](){
    server.sendHeader("Access-Control-Allow-Origin","*");
    server.send_P(200, "text/html", PAGINA_NEURO);
  });
  server.on("/emg", HTTP_GET, [](){
    server.sendHeader("Access-Control-Allow-Origin","*");
    server.send_P(200, "text/html", PAGINA_EMG);
  });

  // ── Rutas de comandos ──
  server.on("/adelante",  HTTP_GET, []{ handleComando("adelante"); });
  server.on("/atras",     HTTP_GET, []{ handleComando("atras"); });
  server.on("/izquierda", HTTP_GET, []{ handleComando("izquierda"); });
  server.on("/derecha",   HTTP_GET, []{ handleComando("derecha"); });
  server.on("/stop",      HTTP_GET, []{ handleComando("stop"); });

  server.begin();
}

// ═══════════════════════════════════════════════════════════
// LOOP
// ═══════════════════════════════════════════════════════════
void loop() {
  server.handleClient();
  // Watchdog: si no llega comando en 3s, detener motores
  if(estadoActual != "stop" && (millis() - tiempoUltimoComando > TIMEOUT_MS)){
    motorStop();
  }
}
