#include <WiFi.h>
#include <WebServer.h>

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);

const int IN1 = 13, IN2 = 12;
const int IN3 = 14, IN4 = 27;

String estadoActual = "stop";
unsigned long tiempoUltimoComando = 0;
const unsigned long TIMEOUT_MS = 3000;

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
.neuro-link{display:block;text-align:center;margin-top:12px;padding:10px;background:var(--panel);border:1px solid var(--border);border-radius:8px;color:var(--accent);text-decoration:none;font-size:11px;letter-spacing:2px;transition:all 0.2s;}
.neuro-link:hover{border-color:var(--accent);box-shadow:var(--glow);}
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
  <a class="neuro-link" href="/neuro">⬡ MODO NEUROCONTROL →</a>
  <a class="neuro-link" href="/EMG" style="margin-top:8px; border-color:var(--cyan); color:var(--cyan);">⚡ EMG REAL / UCI →</a>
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
.back-link{color:var(--dim);text-decoration:none;font-size:10px;letter-spacing:2px;border:1px solid var(--border);padding:6px 12px;border-radius:4px;transition:all 0.2s;}
.back-link:hover{color:var(--cyan);border-color:var(--cyan);}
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

/* ── PALANCAS TOGGLE ── */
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
  <div>
    <div class="header-title">NEUROCONTROL</div>
    <div class="header-sub">// EMG → 9-PERCEP → Σ → WTA → CARRITO</div>
  </div>
  <a class="back-link" href="/">← CONTROL</a>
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

  <!-- PANEL 1: EMG + PALANCAS -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">EMG INPUT</span>
      <span class="panel-sub">señal raw</span>
    </div>
    <div class="panel-body" style="padding:8px;">
      <div class="levers-row">
        <div class="lever-wrap">
          <div class="lever-name L">BRAZO IZQ</div>
          <div class="lever-slot L" id="slotL">
            <div class="lever-track-line L" id="trackL"></div>
            <div class="lever-handle L" id="handleL"></div>
          </div>
          <div class="lever-status L" id="statusL">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar L" id="barL"></div></div>
          <div class="lever-val L" id="valL">0.00</div>
          <div class="lever-hint">click = toggle</div>
        </div>
        <div class="lever-wrap">
          <div class="lever-name R">BRAZO DER</div>
          <div class="lever-slot R" id="slotR">
            <div class="lever-track-line R" id="trackR"></div>
            <div class="lever-handle R" id="handleR"></div>
          </div>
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

  <!-- PANEL 2: SEÑAL PROCESADA -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">SEÑAL PROCESADA</span>
      <span class="panel-sub">rectif + low-pass</span>
    </div>
    <div class="panel-body" style="padding:8px;">
      <canvas class="emg-canvas" id="canvasRect" height="75"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>ENVOLVENTE</span><span style="color:var(--green)">— DER</span></div>
      <canvas class="emg-canvas" id="canvasFilt" height="75" style="margin-top:6px;"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>LOW-PASS τ</span><span style="color:var(--green)">— DER</span></div>
    </div>
  </div>

  <!-- PANEL 3: RED NEURONAL -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">RED NEURONAL</span>
      <span class="panel-sub">9-percep → Σ → WTA</span>
    </div>
    <div class="panel-body" style="padding:4px;">
      <canvas class="nn-canvas" id="canvasNN" height="220"></canvas>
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
        <div class="decision-value" id="decisionText" style="color:#304060;">STANDBY</div>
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
      <span class="panel-sub">vista superior · tiempo real</span>
    </div>
    <canvas class="robot-canvas" id="canvasRobot" height="180"></canvas>
    <div class="robot-state" id="robotState" style="color:var(--dim);">● STANDBY</div>
  </div>

</div>

<script>
// ══════════════════════════════════════════════════════
// MODELO NEURONAL: 9 percepción × 2 brazos → Σ → WTA
// ══════════════════════════════════════════════════════
const TAU   = [0.05,0.10,0.15,0.20,0.25,0.30,0.40,0.55,0.70];
const GAIN  = [2.0, 1.8, 1.6, 1.4, 1.2, 1.0, 0.9, 0.8, 0.7];
const W_PERCEP = [0.15,0.14,0.13,0.12,0.11,0.10,0.09,0.08,0.07];
const N_PERCEP = 9;
const WTA_INHIBICION = 1.5;

let percepL = new Array(N_PERCEP).fill(0);
let percepR = new Array(N_PERCEP).fill(0);
let acumL=0, acumR=0, wtaL=0, wtaR=0;

function activacionPercep(x,tau,gain){
  if(x<=tau) return 0;
  return Math.min(1,(x-tau)*gain);
}
function calcAcumulativa(arr){
  let s=0;
  for(let i=0;i<N_PERCEP;i++) s+=arr[i]*W_PERCEP[i];
  return 1/(1+Math.exp(-8*(s-0.3)));
}
function forwardRed(fL,fR){
  for(let i=0;i<N_PERCEP;i++){
    percepL[i]=activacionPercep(fL,TAU[i],GAIN[i]);
    percepR[i]=activacionPercep(fR,TAU[i],GAIN[i]);
  }
  acumL=calcAcumulativa(percepL);
  acumR=calcAcumulativa(percepR);
  wtaL=Math.max(0, acumL - WTA_INHIBICION*acumR);
  wtaR=Math.max(0, acumR - WTA_INHIBICION*acumL);
}

// ══════════════════════════════════════════════════════
// ESTADO EMG
// ══════════════════════════════════════════════════════
let activeL=false, activeR=false;
let decayL=0, decayR=0;
const BUF=80, ALPHA=0.12;
let rawLB=new Array(BUF).fill(0), rawRB=new Array(BUF).fill(0);
let rectLB=new Array(BUF).fill(0),rectRB=new Array(BUF).fill(0);
let filtLB=new Array(BUF).fill(0),filtRB=new Array(BUF).fill(0);
let filtPL=0, filtPR=0;

function simEMG(active,decay){
  if(active){
    const base=decay*0.82;
    const noise=(Math.random()-0.5)*0.28*decay;
    const burst=Math.abs((Math.random()-0.5)*0.35*decay);
    return Math.min(1,Math.max(0,base+noise+burst));
  }
  return Math.abs((Math.random()-0.5)*0.035);
}

// ══════════════════════════════════════════════════════
// PALANCAS TOGGLE (switch)
// ══════════════════════════════════════════════════════
function setupLever(slotId, handleId, trackId, statusId, side){
  const slot   = document.getElementById(slotId);
  const handle = document.getElementById(handleId);
  const track  = document.getElementById(trackId);
  const status = document.getElementById(statusId);

  const MAX_TOP = 72; // abajo = OFF
  const MIN_TOP = 0;  // arriba = ON
  let isOn = false;

  function setOn(on){
    isOn = on;
    handle.style.transition = 'top 0.25s ease, box-shadow 0.25s';
    handle.style.top = on ? MIN_TOP + 'px' : MAX_TOP + 'px';
    slot.classList.toggle('active', on);
    track.classList.toggle('active', on);
    handle.classList.toggle('active', on);
    status.textContent = on ? 'ON' : 'OFF';
    if(side==='L'){ activeL=on; if(on) decayL=1.0; }
    else           { activeR=on; if(on) decayR=1.0; }
  }

  // Toggle con click o touch
  function toggle(e){ e.preventDefault(); e.stopPropagation(); setOn(!isOn); }

  slot.addEventListener('click',   toggle);
  handle.addEventListener('click', toggle);
  slot.addEventListener('touchend',   toggle, {passive:false});
  handle.addEventListener('touchend', toggle, {passive:false});

  // Inicializar abajo (OFF)
  handle.style.top = MAX_TOP + 'px';
}

setupLever('slotL','handleL','trackL','statusL','L');
setupLever('slotR','handleR','trackR','statusR','R');

// ══════════════════════════════════════════════════════
// CANVASES
// ══════════════════════════════════════════════════════
const cvRaw  =document.getElementById('canvasRaw');
const cvRect =document.getElementById('canvasRect');
const cvFilt =document.getElementById('canvasFilt');
const cvNN   =document.getElementById('canvasNN');
const cvRobot=document.getElementById('canvasRobot');

function resizeAll(){
  [cvRaw,cvRect,cvFilt].forEach(c=>{c.width=c.offsetWidth;});
  cvNN.width=cvNN.offsetWidth; cvRobot.width=cvRobot.offsetWidth;
}
resizeAll(); window.addEventListener('resize',resizeAll);

function drawSig(canvas,dL,dR,cL,cR){
  const ctx=canvas.getContext('2d');
  const w=canvas.width,h=canvas.height;
  ctx.fillStyle='#050810'; ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='rgba(20,40,70,0.7)'; ctx.lineWidth=1;
  for(let i=1;i<4;i++){ctx.beginPath();ctx.moveTo(0,h*i/4);ctx.lineTo(w,h*i/4);ctx.stroke();}
  drawLine(ctx,dL,w,h,cL); drawLine(ctx,dR,w,h,cR);
}
function drawLine(ctx,data,w,h,color){
  ctx.beginPath(); ctx.strokeStyle=color; ctx.lineWidth=1.5;
  const s=w/(data.length-1);
  data.forEach((v,i)=>{const x=i*s,y=h-v*h*0.88-h*0.04; i===0?ctx.moveTo(x,y):ctx.lineTo(x,y);});
  ctx.stroke();
}

// ── Red Neuronal Visual ──
function drawNN(){
  const ctx=cvNN.getContext('2d');
  const w=cvNN.width,h=cvNN.height;
  ctx.fillStyle='#080d18'; ctx.fillRect(0,0,w,h);
  const xP=w*0.18, xA=w*0.58, xW=w*0.88;
  const topG=(i)=>h*0.08+i*(h*0.42/9);
  const botG=(i)=>h*0.52+i*(h*0.42/9);
  const yAL=h*0.25, yAR=h*0.72;
  const rP=Math.min(9,w/28), rA=Math.min(16,w/18), rW=Math.min(14,w/20);

  for(let i=0;i<N_PERCEP;i++){
    const y=topG(i)+rP, s=percepL[i];
    ctx.beginPath(); ctx.strokeStyle=`rgba(0,255,224,${0.06+s*0.5})`; ctx.lineWidth=0.5+s*2;
    ctx.moveTo(xP+rP,y); ctx.lineTo(xA,yAL); ctx.stroke();
  }
  for(let i=0;i<N_PERCEP;i++){
    const y=botG(i)+rP, s=percepR[i];
    ctx.beginPath(); ctx.strokeStyle=`rgba(0,255,150,${0.06+s*0.5})`; ctx.lineWidth=0.5+s*2;
    ctx.moveTo(xP+rP,y); ctx.lineTo(xA,yAR); ctx.stroke();
  }
  if(acumL>0.1||acumR>0.1){
    ctx.beginPath(); ctx.strokeStyle=`rgba(255,60,80,${0.3+Math.abs(acumL-acumR)*0.5})`;
    ctx.lineWidth=1.5; ctx.setLineDash([3,3]);
    ctx.moveTo(xA,yAL); ctx.lineTo(xA,yAR); ctx.stroke(); ctx.setLineDash([]);
  }
  [[yAL,yAL,acumL,wtaL,'#00ffe0'],[yAR,yAR,acumR,wtaR,'#00ff96']].forEach(([ya,yw,a,wt,col])=>{
    const s=Math.max(a,wt), rgb=col==='#00ffe0'?'0,255,224':'0,255,150';
    ctx.beginPath(); ctx.strokeStyle=`rgba(${rgb},${0.1+s*0.7})`; ctx.lineWidth=1+s*2;
    ctx.moveTo(xA+rA,ya); ctx.lineTo(xW-rW,yw); ctx.stroke();
  });
  for(let i=0;i<N_PERCEP;i++) drawNeuron(ctx,xP,topG(i)+rP,rP,percepL[i],'#00ffe0',`τ${i+1}`);
  for(let i=0;i<N_PERCEP;i++) drawNeuron(ctx,xP,botG(i)+rP,rP,percepR[i],'#00ff96',`τ${i+1}`);
  drawNeuron(ctx,xA,yAL,rA,acumL,'#00ffe0','ΣL');
  drawNeuron(ctx,xA,yAR,rA,acumR,'#00ff96','ΣR');
  drawNeuron(ctx,xW,yAL,rW,wtaL,wtaL>wtaR?'#ffc800':'#304060','WL');
  drawNeuron(ctx,xW,yAR,rW,wtaR,wtaR>wtaL?'#ffc800':'#304060','WR');
  ctx.font='bold 8px Courier New'; ctx.textAlign='center'; ctx.textBaseline='bottom';
  ctx.fillStyle='#00ffe0'; ctx.fillText('PERCEP',xP,h-2);
  ctx.fillStyle='#ffc800'; ctx.fillText('Σ ACUM',xA,h-2);
  ctx.fillStyle='#ff9000'; ctx.fillText('WTA',xW,h-2);
  ctx.font='8px Courier New'; ctx.textAlign='left';
  ctx.fillStyle='rgba(0,255,224,0.6)'; ctx.fillText('IZQ ×9',2,topG(4));
  ctx.fillStyle='rgba(0,255,150,0.6)'; ctx.fillText('DER ×9',2,botG(4));
}

function drawNeuron(ctx,x,y,r,v,baseColor,label){
  const rgb=baseColor==='#00ffe0'?'0,255,224':baseColor==='#00ff96'?'0,255,150':baseColor==='#ffc800'?'255,200,0':'48,64,96';
  const grd=ctx.createRadialGradient(x,y,0,x,y,r*2.2);
  grd.addColorStop(0,`rgba(${rgb},${0.25*v})`); grd.addColorStop(1,'rgba(0,0,0,0)');
  ctx.fillStyle=grd; ctx.beginPath(); ctx.arc(x,y,r*2.2,0,Math.PI*2); ctx.fill();
  ctx.beginPath(); ctx.arc(x,y,r,0,Math.PI*2);
  ctx.fillStyle=`rgba(${rgb},${0.15+v*0.85})`; ctx.fill();
  ctx.strokeStyle=`rgba(${rgb},0.8)`; ctx.lineWidth=1; ctx.stroke();
  if(r>=9){
    ctx.fillStyle='rgba(255,255,255,0.9)';
    ctx.font=`bold ${Math.max(6,r*0.55)}px Courier New`;
    ctx.textAlign='center'; ctx.textBaseline='middle';
    ctx.fillText(v.toFixed(2),x,y);
  }
  ctx.fillStyle=`rgba(${rgb},0.6)`;
  ctx.font=`${Math.max(6,r*0.5)}px Courier New`;
  ctx.textAlign='center'; ctx.textBaseline='top';
  ctx.fillText(label,x,y+r+2);
}

// ── Robot ──
let robotAngle=0,wheelRot=0,animT=0,robotState='idle';

function drawRobot(){
  const ctx=cvRobot.getContext('2d');
  const w=cvRobot.width,h=cvRobot.height;
  ctx.fillStyle='#0a0f1e'; ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='rgba(25,40,70,0.5)'; ctx.lineWidth=1;
  for(let x=0;x<w;x+=28){ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,h);ctx.stroke();}
  for(let y=0;y<h;y+=28){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke();}
  const cx=w/2,cy=h/2;
  animT+=0.07;
  const al=100+80*Math.abs(Math.sin(animT*2));
  if(robotState==='forward'){
    ctx.strokeStyle=`rgba(255,200,0,${al/255})`; ctx.lineWidth=3;
    [-14,0,14].forEach(ox=>{ctx.beginPath();ctx.moveTo(cx+ox,cy-85);ctx.lineTo(cx+ox,cy-58);ctx.stroke();});
    arrowHead(ctx,cx,cy-85,0,'rgba(255,200,0,0.85)');
  }else if(robotState==='left'){
    ctx.strokeStyle=`rgba(0,255,224,${al/255})`; ctx.lineWidth=3;
    ctx.beginPath();ctx.arc(cx,cy,68,Math.PI*0.55,Math.PI*1.1);ctx.stroke();
    arrowHead(ctx,cx-48,cy-38,-42,'rgba(0,255,224,0.85)');
  }else if(robotState==='right'){
    ctx.strokeStyle=`rgba(0,255,150,${al/255})`; ctx.lineWidth=3;
    ctx.beginPath();ctx.arc(cx,cy,68,Math.PI*(-0.1),Math.PI*(-0.55));ctx.stroke();
    arrowHead(ctx,cx+48,cy-38,42,'rgba(0,255,150,0.85)');
  }
  ctx.save(); ctx.translate(cx,cy); ctx.rotate(robotAngle*Math.PI/180);
  const bw=50,bh=68;
  ctx.fillStyle='rgba(0,0,0,0.35)'; rrect(ctx,-bw/2+3,-bh/2+3,bw,bh,7); ctx.fill();
  const g=ctx.createLinearGradient(-bw/2,-bh/2,bw/2,bh/2);
  g.addColorStop(0,'#304070');g.addColorStop(0.5,'#1e3058');g.addColorStop(1,'#122040');
  ctx.fillStyle=g; ctx.strokeStyle='rgba(70,110,200,0.8)'; ctx.lineWidth=2;
  rrect(ctx,-bw/2,-bh/2,bw,bh,7); ctx.fill(); ctx.stroke();
  ctx.fillStyle='#00ffe0';
  ctx.beginPath();ctx.moveTo(0,-bh/2-11);ctx.lineTo(-7,-bh/2+2);ctx.lineTo(7,-bh/2+2);ctx.closePath();ctx.fill();
  ctx.fillStyle='#243c80'; ctx.strokeStyle='rgba(30,100,255,0.7)'; ctx.lineWidth=1;
  ctx.beginPath();ctx.arc(0,0,15,0,Math.PI*2);ctx.fill();ctx.stroke();
  ctx.strokeStyle='rgba(0,255,224,0.5)'; ctx.lineWidth=1;
  ctx.beginPath();ctx.moveTo(-10,0);ctx.lineTo(10,0);ctx.moveTo(0,-10);ctx.lineTo(0,10);ctx.stroke();
  wheel(ctx,-bw/2-10,-13,wtaL); wheel(ctx,bw/2-2,-13,wtaR);
  ctx.restore();
}

function wheel(ctx,x,y,spd){
  const c=spd>0.3?'#00cc60':'#2a3c60';
  ctx.fillStyle=c; rrect(ctx,x,y,12,26,3); ctx.fill();
  ctx.strokeStyle='rgba(0,0,0,0.5)'; ctx.lineWidth=2;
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
  idle:    {txt:'STANDBY',    col:'#304060',rs:'● STANDBY',    rc:'#304060'},
  left:    {txt:'IZQ GANA ◀',col:'#00ffe0',rs:'◀ GIRANDO IZQ',rc:'#00ffe0'},
  right:   {txt:'DER GANA ▶',col:'#00ff96',rs:'▶ GIRANDO DER',rc:'#00ff96'},
  forward: {txt:'EMPATE ▲',  col:'#ffc800',rs:'▲ AVANZANDO',  rc:'#ffc800'},
};

function actualizarDecision(){
  const haySenal=decayL>0.08||decayR>0.08;
  if(!haySenal){
    robotState='idle';
  }else if(wtaL<0.05&&wtaR<0.05){
    robotState=(acumL>0.2&&acumR>0.2)?'forward':'idle';
  }else if(wtaL>=wtaR){
    robotState='left';
  }else{
    robotState='right';
  }
  const d=DEC[robotState];
  const dtxt=document.getElementById('decisionText');
  dtxt.textContent=d.txt; dtxt.style.color=d.col;
  dtxt.style.textShadow=robotState!=='idle'?`0 0 12px ${d.col}88`:'none';
  document.getElementById('dbarL').style.width=(acumL*100)+'%';
  document.getElementById('dbarR').style.width=(acumR*100)+'%';
  const delta=Math.abs(acumL-acumR);
  document.getElementById('dbarD').style.width=(delta*100)+'%';
  document.getElementById('dvalL').textContent=acumL.toFixed(2);
  document.getElementById('dvalR').textContent=acumR.toFixed(2);
  document.getElementById('dvalD').textContent=delta.toFixed(2);
  const rs=document.getElementById('robotState');
  rs.textContent=d.rs; rs.style.color=d.rc;
  if(robotState==='left')   {robotAngle-=2.2;wheelRot+=3;}
  else if(robotState==='right')  {robotAngle+=2.2;wheelRot+=3;}
  else if(robotState==='forward'){wheelRot+=4;}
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

// ── Flow bar ──
let flowStep=0;
function updateFlow(on){
  document.querySelectorAll('.flow-item').forEach((el,i)=>el.classList.toggle('active',on&&i<=flowStep));
  if(on) flowStep=(flowStep+1)%7; else flowStep=0;
}

// ── Tick 20 FPS ──
setInterval(()=>{
  if(activeL) decayL=Math.min(1,decayL+0.06);
  else        decayL=Math.max(0,decayL*0.90);
  if(activeR) decayR=Math.min(1,decayR+0.06);
  else        decayR=Math.max(0,decayR*0.90);

  const sL=simEMG(activeL,decayL), sR=simEMG(activeR,decayR);
  const eL=decayL*0.88, eR=decayR*0.88;
  document.getElementById('valL').textContent=eL.toFixed(2);
  document.getElementById('valR').textContent=eR.toFixed(2);
  document.getElementById('barL').style.width=(eL*100)+'%';
  document.getElementById('barR').style.width=(eR*100)+'%';

  const rL=Math.abs(sL), rR=Math.abs(sR);
  filtPL=ALPHA*rL+(1-ALPHA)*filtPL;
  filtPR=ALPHA*rR+(1-ALPHA)*filtPR;

  rawLB.push(sL);rawLB.shift(); rawRB.push(sR);rawRB.shift();
  rectLB.push(rL);rectLB.shift(); rectRB.push(rR);rectRB.shift();
  filtLB.push(filtPL);filtLB.shift(); filtRB.push(filtPR);filtRB.shift();

  forwardRed(filtPL,filtPR);
  drawSig(cvRaw, rawLB, rawRB, 'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');
  drawSig(cvRect,rectLB,rectRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');
  drawSig(cvFilt,filtLB,filtRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');
  drawNN();
  actualizarDecision();
  drawRobot();
  updateFlow(decayL>0.08||decayR>0.08);

  const cmd=robotState==='forward'?'adelante':robotState==='left'?'izquierda':robotState==='right'?'derecha':'stop';
  enviarCarrito(cmd);
},50);
</script></body></html>
)rawliteral";


const char PAGINA_EMG_REAL[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="es"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>EMG REAL // UCI</title>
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
.back-link{color:var(--dim);text-decoration:none;font-size:10px;letter-spacing:2px;border:1px solid var(--border);padding:6px 12px;border-radius:4px;transition:all 0.2s;}
.back-link:hover{color:var(--cyan);border-color:var(--cyan);}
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

/* ── PALANCAS TOGGLE ── */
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
.scanner-container{display:flex;justify-content:center;align-items:center;height:120px;position:relative;}
.bicep-container{display:flex;justify-content:space-around;align-items:center;height:120px;padding:10px;}
</style></head><body>

<div class="header">
  <div>
    <div class="header-title">EMG REAL // UCI</div>
    <div class="header-sub">SEÑAL FÍSICA → FILTRO/GAIN → 9-PERCEP → WTA → RED/CARRITO</div>
  </div>
  <a class="back-link" href="/">← CONTROL</a>
</div>

<div class="flow-bar">
  <span class="flow-item" id="fi0">⚡ EMG REAL</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi1">∿ RECTIF</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi2">◈ AMPLIF+FIL</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi3">○×9 PERCEP</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi4">Σ ACUM</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi5">⚔ WTA</span><span class="flow-arrow">→</span>
  <span class="flow-item" id="fi6">🤖 CARRITO</span>
</div>

<div class="main">

  <!-- INFO PANEL -->
  <div class="panel span2">
    <div class="panel-header">
      <span class="panel-title">INFO DEL DATASET</span>
      <span class="panel-sub">UCI Physical Action Data Set</span>
    </div>
    <div class="panel-body" style="font-size:11px; color:var(--text); line-height:1.6;">
      <strong>Dataset:</strong> <span style="color:var(--cyan)">EMG Physical Action Data Set (UCI)</span> <br>
      <strong>Sujeto:</strong> Subject 1 | <strong>Acción:</strong> Pulling (Agresivo) | <strong>Muestras:</strong> 1074 <br>
      <span style="color:var(--dim)"><em>Descripción:</em> Señales EMG reales durante la acción física de "Tirar". 
      Se ha implementado un <strong>Amplificador Dínámico (P90)</strong> y un detector de envolvente (Fast Attack, Slow Release) 
      para solucionar el problema de amplitud baja (Normalización), permitiendo activar la Red Neuronal y detectar empates eficazmente.</span>
    </div>
  </div>

  <!-- BICEP ANIMATION PANEL -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">MÚSCULOS</span>
      <span class="panel-sub">actividad bicep</span>
    </div>
    <div class="panel-body bicep-container">
      <div style="text-align:center;">
        <svg width="60" height="90" viewBox="0 0 100 150">
          <ellipse cx="50" cy="75" rx="20" ry="50" fill="var(--cyan)" opacity="0.3" id="bicepL_base" />
          <ellipse cx="50" cy="75" rx="15" ry="40" fill="var(--cyan)" opacity="0.9" id="bicepL" style="transform-origin: 50% 50%; transition: transform 0.05s linear;" />
        </svg>
        <div style="font-size:8px; color:var(--cyan); margin-top:2px; font-weight:bold; letter-spacing:1px;">BICEP IZQ</div>
      </div>
      <div style="text-align:center;">
        <svg width="60" height="90" viewBox="0 0 100 150">
          <ellipse cx="50" cy="75" rx="20" ry="50" fill="var(--green)" opacity="0.3" id="bicepR_base" />
          <ellipse cx="50" cy="75" rx="15" ry="40" fill="var(--green)" opacity="0.9" id="bicepR" style="transform-origin: 50% 50%; transition: transform 0.05s linear;" />
        </svg>
        <div style="font-size:8px; color:var(--green); margin-top:2px; font-weight:bold; letter-spacing:1px;">BICEP DER</div>
      </div>
    </div>
  </div>

  <!-- PANEL 1: EMG + PALANCAS -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">EMG INPUT (REAL)</span>
      <span class="panel-sub">señal uci ds</span>
    </div>
    <div class="panel-body" style="padding:8px;">
      <div class="levers-row">
        <div class="lever-wrap">
          <div class="lever-name L">BRAZO IZQ</div>
          <div class="lever-slot L" id="slotL">
            <div class="lever-track-line L" id="trackL"></div>
            <div class="lever-handle L" id="handleL"></div>
          </div>
          <div class="lever-status L" id="statusL">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar L" id="barL"></div></div>
          <div class="lever-val L" id="valL">0.00</div>
          <div class="lever-hint">click = restart</div>
        </div>
        <div class="lever-wrap">
          <div class="lever-name R">BRAZO DER</div>
          <div class="lever-slot R" id="slotR">
            <div class="lever-track-line R" id="trackR"></div>
            <div class="lever-handle R" id="handleR"></div>
          </div>
          <div class="lever-status R" id="statusR">OFF</div>
          <div class="lever-bar-wrap"><div class="lever-bar R" id="barR"></div></div>
          <div class="lever-val R" id="valR">0.00</div>
          <div class="lever-hint">click = restart</div>
        </div>
      </div>
      <canvas class="emg-canvas" id="canvasRaw" height="75"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ raw</span><span>SEÑAL REAL</span><span style="color:var(--green)">— DER raw</span></div>
    </div>
  </div>

  <!-- PANEL 2: SEÑAL PROCESADA -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">SEÑAL PROCESADA</span>
      <span class="panel-sub">rectif + amplif + env</span>
    </div>
    <div class="panel-body" style="padding:8px;">
      <canvas class="emg-canvas" id="canvasRect" height="75"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>ABSOLUTO (RECTIF)</span><span style="color:var(--green)">— DER</span></div>
      <canvas class="emg-canvas" id="canvasFilt" height="75" style="margin-top:6px;"></canvas>
      <div class="sig-legend"><span style="color:var(--cyan)">— IZQ</span><span>ENFOQUE P90 + ENV</span><span style="color:var(--green)">— DER</span></div>
    </div>
  </div>

  <!-- SURPRISE PANEL -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">NEURAL SCANNER</span>
      <span class="panel-sub">espectro y sinapsis</span>
    </div>
    <div class="panel-body scanner-container">
      <canvas id="scannerCanvas" width="160" height="160" style="display:block; border-radius: 50%; box-shadow: 0 0 20px rgba(0,255,224,0.1) inset;"></canvas>
      <div style="position:absolute; bottom:5px; font-size:7px; color:var(--dim); letter-spacing:2px;">CYBERNETIC_SCAN_V1</div>
    </div>
  </div>

  <!-- PANEL 3: RED NEURONAL -->
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">RED NEURONAL</span>
      <span class="panel-sub">9-percep → Σ → WTA</span>
    </div>
    <div class="panel-body" style="padding:4px;">
      <canvas class="nn-canvas" id="canvasNN" height="220"></canvas>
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
        <div class="decision-value" id="decisionText" style="color:#304060;">STANDBY</div>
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
  <div class="panel">
    <div class="panel-header">
      <span class="panel-title">ROBOT DIFERENCIAL</span>
      <span class="panel-sub">vista superior · tiempo real</span>
    </div>
    <canvas class="robot-canvas" id="canvasRobot" height="180"></canvas>
    <div class="robot-state" id="robotState" style="color:var(--dim);">● STANDBY</div>
  </div>

</div>

<script>
// ================= DATA =================
const emgDataL = [-1.0, 1.0, -1.0, 1.0, 0.746, -1.0, 0.68, 1.0, 1.0, 1.0, 0.263, -0.871, -1.0, 0.352, 1.0, 0.859, -1.0, 0.635, 0.732, -1.0, 1.0, 1.0, -1.0, 1.0, -0.855, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 1.0, -0.365, -0.281, -0.096, 1.0, -1.0, 1.0, -1.0, -0.126, -1.0, 1.0, 1.0, 0.638, -0.661, 0.187, 1.0, -1.0, 1.0, -0.436, -1.0, 1.0, -1.0, -0.447, 0.654, -1.0, 1.0, 0.784, -0.236, -1.0, 1.0, -0.428, -0.25, 0.088, 0.208, -0.075, 0.064, 0.072, 0.041, 0.018, -0.067, -0.071, 0.071, 0.054, -0.135, -0.011, -1.0, 0.058, -0.21, 0.728, -0.373, 0.231, 0.092, -0.742, 0.289, 0.491, -0.569, -0.028, 0.098, -0.338, 0.263, -0.291, 0.095, 0.106, 0.043, -0.238, -0.022, 0.047, -0.002, -0.363, -0.145, 0.377, -0.936, -0.27, 0.354, -0.315, 0.234, -0.388, 0.068, 0.682, 0.619, 0.198, -0.369, -0.733, -0.118, 0.763, -0.859, 0.098, 0.016, 0.102, 0.468, -0.159, 0.443, -1.0, 1.0, -0.851, -0.908, 1.0, -0.418, -1.0, -1.0, 0.475, -0.058, -1.0, 0.355, 0.1, -0.585, -0.435, -0.389, 1.0, 0.475, -1.0, 0.682, 0.845, -1.0, 1.0, -1.0, -0.151, 1.0, -1.0, -0.03, 0.622, -0.547, -0.563, -0.157, 0.213, -0.271, 0.126, -0.852, 1.0, -0.429, -0.14, 1.0, 1.0, -0.923, 1.0, -0.449, -1.0, 1.0, 1.0, 0.272, 1.0, -1.0, 1.0, 1.0, -0.884, 1.0, 0.459, -1.0, -0.144, 0.26, -0.317, 0.002, 0.166, 0.107, 0.124, -0.152, 0.102, 0.1, -0.041, -0.181, 0.126, 0.018, -0.14, 0.174, -0.037, -0.026, 0.032, -0.08, -0.171, 0.221, -0.211, -0.076, -0.138, -0.385, 0.452, -0.468, 0.845, 0.605, -0.469, 0.809, -0.117, 0.619, -0.141, -0.238, 0.149, -0.21, 0.059, -0.132, 0.102, -0.051, 0.198, 0.128, -0.241, 0.107, 0.24, 0.126, -0.205, -0.19, 0.262, -0.019, 0.158, -0.175, 0.043, 0.023, -0.107, -0.013, -0.052, -0.089, -0.369, 0.67, -0.605, 1.0, -0.063, 0.728, -0.365, 0.021, 0.191, -0.868, 0.89, 0.817, -0.839, -0.029, -0.596, 0.488, -0.079, -0.462, 0.142, -0.507, -1.0, -0.953, -0.586, 1.0, -1.0, -1.0, -1.0, 1.0, -0.689, -1.0, 1.0, -1.0, 1.0, -1.0, -1.0, 0.752, 1.0, 0.04, -1.0, 0.862, 1.0, -1.0, 1.0, -0.692, 1.0, 0.716, -1.0, -0.096, 0.39, -1.0, 1.0, 1.0, -1.0, 1.0, -1.0, -0.826, 1.0, 1.0, 1.0, -1.0, 1.0, -1.0, 1.0, -1.0, -0.684, 0.184, 1.0, 1.0, -0.554, -0.907, -0.624, 0.093, 0.223, 0.142, 0.025, -0.016, -0.12, 0.013, -0.066, -0.098, -0.048, 0.071, 0.037, 0.093, -0.12, -0.025, -0.135, -0.018, 0.023, 0.068, -0.026, -0.126, -0.038, 0.126, -0.009, 0.106, -0.114, 0.056, -0.035, -0.069, -0.054, 0.053, 0.086, 0.042, -0.04, 0.019, 0.083, -0.183, 0.129, -0.111, 0.097, -0.078, -0.013, 0.213, -0.107, -0.859, 0.713, 0.105, 0.303, 0.161, 0.91, -1.0, -1.0, 1.0, -1.0, 0.583, -0.324, -0.047, -0.586, 0.735, -0.644, 0.436, -0.123, 0.213, -0.219, -0.604, 0.54, 0.267, -1.0, 0.763, -0.794, 0.053, -0.287, 0.119, -0.749, 1.0, 0.135, -1.0, -0.072, 1.0, -1.0, 0.504, 1.0, -0.487, -0.521, 1.0, -1.0, 1.0, -0.563, 0.67, -1.0, -0.341, -0.442, -1.0, 1.0, -0.644, 1.0, -0.593, -0.324, -1.0, 1.0, -1.0, -1.0, -0.768, 0.003, -1.0, 1.0, 0.392, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 0.898, 0.842, -1.0, 0.079, -0.313, 0.8, 1.0, -0.486, -0.587, 1.0, -0.641, -0.971, -1.0, 1.0, -1.0, 1.0, -0.337, -1.0, 1.0, -0.773, 1.0, 0.091, -0.3, 0.128, 0.05, 0.093, -0.259, -0.127, 0.11, 0.245, -0.126, -0.071, 0.068, 0.02, -0.007, 0.098, 0.007, 0.013, -0.048, 0.126, 0.234, -0.103, -0.074, 0.076, -0.527, 0.11, 0.407, 0.124, -0.154, -0.281, 0.556, 0.132, 0.491, -0.147, -0.306, 0.175, -0.084, -0.124, 0.054, 0.426, 0.078, -0.387, -0.38, -0.092, -0.552, 0.572, -0.281, 0.251, 0.459, -0.032, -0.009, 0.194, 0.04, -0.563, 0.242, -0.072, -0.335, -0.273, 0.524, -0.194, 0.874, 0.26, -0.075, 0.007, -0.142, 0.242, -0.04, -0.107, 0.214, -0.026, -0.606, -0.749, -0.179, 0.833, -1.0, 1.0, -1.0, -1.0, 1.0, -0.433, 1.0, -1.0, -0.237, 1.0, 1.0, 0.914, -1.0, -1.0, 1.0, 0.603, -0.661, -0.541, -1.0, 1.0, -1.0, -0.9, 0.418, 0.126, -1.0, 1.0, -1.0, 1.0, -0.908, -0.692, 0.8, -1.0, 0.347, 1.0, -1.0, -1.0, 1.0, -1.0, 1.0, 0.716, -1.0, 1.0, 0.485, 0.28, -0.047, -1.0, -0.113, 0.247, 0.229, 0.182, 0.024, -0.002, -0.028, -0.027, -0.004, -0.053, -0.025, 0.065, -0.117, 0.145, -0.051, -0.034, 0.054, 0.015, 0.067, 0.018, 0.028, -0.026, -0.661, 1.0, -0.403, -0.038, 1.0, 0.394, -0.47, -0.021, -0.304, 0.169, 0.021, 0.538, -0.066, -0.016, -0.086, 0.051, 0.267, 0.013, -0.291, -0.207, 0.325, -0.01, -0.052, 0.342, 0.161, 0.106, 0.664, -0.079, 0.245, -0.265, 0.135, -0.055, 0.308, -0.113, 0.155, 0.045, 0.015, 0.469, -0.505, 0.436, 0.28, -0.411, -0.936, 0.148, 0.182, -0.293, 0.682, 1.0, 0.403, -0.593, 1.0, -1.0, 1.0, 0.459, -0.92, 1.0, -1.0, 1.0, 0.992, -1.0, 1.0, 1.0, -1.0, 0.326, 1.0, -1.0, 1.0, -1.0, -1.0, 0.686, -0.096, -0.95, 0.842, 1.0, -1.0, 0.169, -0.464, -1.0, -1.0, 1.0, -1.0, 0.432, 1.0, 1.0, -0.052, 0.327, -1.0, 0.203, 0.146, 0.092, 0.081, 0.087, 0.035, 0.122, 0.046, -0.008, 0.052, -0.004, -0.03, -0.019, 0.017, -0.001, 1.0, -0.817, 0.19, 0.619, 0.507, 0.287, -0.403, 0.327, -0.449, 1.0, -0.26, -0.004, 0.041, 0.037, -0.026, 0.057, -0.069, -0.089, 0.022, 0.015, 0.025, 0.01, -0.129, 0.079, -0.069, -0.142, 0.247, -0.087, -0.046, -0.073, -0.27, 0.159, 0.194, 0.249, 0.358, 0.457, -0.034, 0.747, 0.18, 0.119, 0.322, -0.757, 0.322, -0.202, -1.0, 0.368, -1.0, 1.0, -1.0, 0.78, -1.0, 0.231, -0.749, 1.0, 0.845, -1.0, 1.0, -0.967, -1.0, 1.0, -1.0, 0.247, -0.755, -0.207, 0.989, 1.0, -1.0, -0.651, 0.926, -1.0, -1.0, 1.0, -1.0, 0.874, -1.0, 1.0, -0.518, 1.0, -1.0, -1.0, -0.194, -1.0, -0.576, 1.0, 0.83, -0.946, -1.0, 0.989, 1.0, -1.0, 0.572, -0.787, 1.0, -1.0, -0.732, 1.0, -1.0, 1.0, -0.667, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 0.312, 1.0, -1.0, 0.696, 1.0, -1.0, 1.0, -0.27, 0.732, -0.805, -0.141, 0.136, 0.114, 0.143, 0.017, 0.058, 0.023, -0.019, 0.038, -0.028, -0.016, 0.068, -0.038, 0.027, -0.006, -0.019, 0.003, 0.006, 0.025, 0.426, -0.084, 0.007, 0.522, -0.421, 0.079, 0.556, -0.556, -0.091, 1.0, -0.352, -0.234, -0.624, -0.187, 0.459, -0.477, 0.452, 0.152, -0.367, -0.211, 0.184, -0.447, 0.361, 0.622, -0.349, 0.095, -0.177, -0.077, 0.121, 0.184, -0.05, 0.014, 0.042, 0.041, 0.065, 0.261, -0.098, 0.065, -0.043, -0.076, 0.294, 0.022, 0.164, -0.38, 0.287, -0.66, 0.485, -0.289, -0.236, -0.025, -0.097, 0.631, -0.027, -0.479, 0.282, -0.11, -1.0, 0.583, 0.826, -0.552, 0.418, -0.924, 0.117, 0.716, -1.0, 1.0, -0.683, -1.0, -1.0, 1.0, -1.0, 1.0, -0.272, -0.803, 1.0, -0.97, 1.0, -1.0, 0.403, -0.468, 0.046, -0.369, 1.0, 0.068, -1.0, -1.0, 1.0, -0.435, 0.54, -1.0, 0.735, 0.053, -1.0, 0.955, 0.523, -0.135, -0.153, -0.501, 0.768, -0.33, -0.835, 1.0, 0.225, -0.839, 0.245, -0.01, -0.288, -0.049, 0.057, 0.035, 0.084, 0.048, -0.011, 0.014, 0.018, -0.004, -0.022, -0.026, -0.033, -0.035, 0.006, -0.161, 0.605, -0.093, 0.216, 0.083, 0.149, -0.074, -0.007, 0.026, -0.511, -0.079, 0.08, -0.136, -0.043, 0.272, -0.27, 0.491, -0.171, -0.083, 0.396, -1.0, 0.232, 0.007, 0.01, -0.138, -0.483, -0.225, 0.491, -0.086, 0.586, -0.178, 0.752, -0.462, 0.491, -0.186, 0.274, -0.217, -1.0, 0.638, -0.032, 0.009, 0.057, 0.01, -0.227, 0.201, -0.33, -0.315, -0.227, -0.067, -0.583, 0.229, -0.239, 0.151, -0.692, 1.0, -1.0, -0.875, -0.684, 1.0, -1.0, 0.158, -0.652, -0.406, 0.972, 0.682, 1.0, 1.0, -1.0, -0.17, 0.586, -1.0, -0.045, 1.0, -0.217, -0.742, 1.0, -0.27, -0.982, 0.426, -1.0, 1.0, -1.0, 1.0, 1.0, -0.483, -0.563, -1.0, 0.16, 0.184, -0.955, 1.0, -0.936, -0.126, -1.0, 1.0, -0.604, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 1.0, -0.569, 1.0, -0.955, -0.593, 1.0, -0.405, -0.259, -0.011, 0.164, 0.111, -0.017, 0.017, 0.056, -0.105, 0.011, -0.007, 0.054, 0.043, -0.04, -0.093, -0.043, 0.007, 0.032, 0.017, 0.11, 0.037];
const emgDataR = [0.27, -0.052, -1.0, 1.0, -1.0, 1.0, -1.0, 1.0, -1.0, -0.485, 0.957, -1.0, 1.0, -0.138, -1.0, 0.769, 1.0, -0.986, 1.0, 0.146, -1.0, 0.187, 1.0, -1.0, 1.0, -0.998, 0.675, 0.456, -1.0, 1.0, -0.8, 0.924, -0.462, -1.0, 1.0, -0.503, -0.978, 1.0, -0.95, -0.845, 0.658, -0.369, -0.725, 1.0, 0.358, 0.105, -1.0, 1.0, -1.0, 1.0, -1.0, -1.0, -0.064, -0.92, 1.0, -1.0, 1.0, -0.772, -0.656, 0.358, -0.089, -0.086, 0.089, 0.083, 0.074, -0.023, 0.065, 0.007, 0.023, 0.003, 0.001, 0.018, -0.141, -0.034, -0.181, 0.324, -0.026, 0.045, -0.27, 0.625, 0.214, 0.06, 0.23, 0.156, -0.781, -0.177, 0.416, 0.44, -0.502, 0.203, 0.035, -0.348, -0.068, 0.274, -0.469, -0.121, 0.23, -0.118, -0.001, 0.153, 0.109, -0.681, 0.608, 0.894, -0.295, -0.416, -0.074, 0.322, -0.101, -0.022, 0.036, -0.444, -0.233, -0.828, -0.038, -0.311, 0.03, 0.322, -0.091, -0.239, 0.136, 0.046, 0.111, 0.751, -0.515, -0.119, 1.0, -0.889, -0.426, 0.973, -1.0, -1.0, 1.0, 0.466, -1.0, 1.0, -1.0, -0.19, -0.218, 1.0, 0.793, -1.0, 1.0, -1.0, 0.389, 0.84, -1.0, 1.0, 0.658, -1.0, -0.239, 1.0, -0.621, 0.354, -1.0, 1.0, -0.516, -0.253, -1.0, 1.0, 0.658, -0.192, -0.472, 0.742, -1.0, 0.216, 0.354, -0.547, 1.0, -0.502, -1.0, 1.0, -1.0, 1.0, -1.0, -0.168, -0.733, 1.0, 0.031, -1.0, 0.167, -0.252, 0.005, 0.059, -0.024, 0.019, 0.045, -0.014, 0.041, -0.042, -0.028, -0.018, 0.037, 0.022, -0.131, -0.007, -0.07, 0.223, -0.186, -0.008, -0.01, -0.161, 0.358, 0.485, 0.183, -0.403, 0.111, 0.102, -0.281, 0.541, -0.56, 0.235, -0.332, -0.001, -0.158, 0.303, 0.062, 0.321, -0.42, -0.211, 0.251, -0.186, -0.158, 0.127, 0.072, -0.448, 0.144, -0.072, -0.018, -0.1, 0.008, -0.004, 0.103, -0.013, -0.135, 0.013, -0.018, -0.318, -0.032, -0.102, -0.037, -0.03, 0.083, 0.063, 0.134, -0.227, 0.129, -0.596, 1.0, -0.866, -0.168, -1.0, 1.0, -1.0, 0.821, -1.0, 1.0, -1.0, -0.895, 1.0, -1.0, 1.0, 0.387, 1.0, -1.0, -0.868, 0.507, -1.0, 0.331, -0.077, 0.011, 1.0, -1.0, -1.0, 1.0, -0.733, 0.08, 0.59, -0.086, -0.455, -0.283, 0.068, -0.09, -0.686, 1.0, -1.0, 1.0, -1.0, -0.487, 0.288, 1.0, -1.0, 1.0, 0.255, -1.0, 1.0, -0.083, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 0.655, 1.0, -1.0, -1.0, 1.0, -1.0, 1.0, 0.184, -0.797, -0.112, 0.235, 0.055, -0.008, 0.025, -0.007, 0.05, 0.084, 0.038, -0.019, 0.021, -0.072, -0.079, -0.102, 0.089, -0.184, 0.358, -0.101, -0.124, 0.088, -0.05, -0.043, -0.023, -0.035, 0.004, 0.062, -0.074, 0.04, -0.083, -0.05, 0.055, 0.023, -0.026, -0.027, -0.038, 0.167, 0.051, -0.043, 0.023, -0.05, 0.391, -0.158, 0.005, 0.251, -0.498, 0.056, 0.524, 0.641, -1.0, 0.971, -0.241, 0.652, -0.999, -1.0, 0.585, 0.739, -0.704, -0.115, 0.052, 0.692, -0.266, -0.201, 0.055, 0.016, -0.268, 0.051, -0.021, 0.2, 0.001, -0.462, 0.104, -0.159, 0.439, -0.402, 0.336, 1.0, -0.68, -1.0, -1.0, 1.0, -0.851, -1.0, 1.0, -1.0, -1.0, 1.0, 0.583, -1.0, 1.0, -1.0, -1.0, -1.0, 1.0, -1.0, -0.376, -0.589, -0.28, 0.873, 1.0, -0.62, -1.0, -1.0, -0.5, -0.363, -0.978, 1.0, -0.138, -1.0, -0.149, 0.001, -0.8, 1.0, -0.456, -0.744, -1.0, 1.0, -1.0, 1.0, -0.487, -0.63, 1.0, -1.0, -1.0, 1.0, 1.0, 0.753, -0.691, -1.0, -0.086, -0.768, -0.276, 1.0, -0.053, 0.842, -0.448, -1.0, 1.0, -0.906, -0.445, 0.641, -0.092, -0.1, 0.024, 0.009, 0.018, 0.063, 0.038, -0.026, -0.024, 0.035, 0.03, 0.038, -0.175, 0.292, 0.131, -0.168, 0.002, -0.079, -0.177, -0.001, 0.857, -0.239, 0.062, 0.231, -0.107, 0.164, 0.928, -0.319, 0.055, -0.012, 0.124, -0.105, 0.072, -0.153, -0.402, -0.062, -0.055, 0.079, 0.389, -0.134, 0.019, -0.003, 0.099, -0.276, 0.38, -0.07, -0.114, 0.043, 0.046, -0.028, 0.003, 0.091, -0.069, 0.062, -0.041, -0.01, 0.039, 0.011, 0.025, -0.212, -0.673, 0.489, -0.077, 1.0, -1.0, 1.0, 0.214, -1.0, 1.0, -1.0, 1.0, -1.0, 1.0, -0.952, -1.0, 1.0, -0.657, -1.0, -0.515, 0.17, -1.0, 1.0, -1.0, -0.757, 0.139, -1.0, 0.585, 0.535, 0.272, 1.0, -0.757, -0.455, 0.076, -0.256, -1.0, 1.0, -1.0, 1.0, -0.704, -0.952, -1.0, 1.0, -1.0, -1.0, 1.0, 0.574, -1.0, 1.0, 0.156, -1.0, -0.436, 0.485, 0.047, 0.025, 0.067, -0.007, -0.003, -0.007, 0.018, -0.037, -0.053, -0.168, 0.557, -0.184, 0.053, 0.011, -0.054, 0.049, -0.013, 0.011, -0.02, -0.006, -0.07, 0.168, 0.367, -0.058, -0.177, 0.164, 0.052, -0.179, 0.05, -0.014, 0.137, 0.004, 0.016, -0.132, 0.184, -0.054, 0.076, -0.122, -0.058, 0.035, -0.077, 0.033, -0.05, -0.179, -0.151, 0.006, 0.065, 0.022, 0.022, -0.031, -0.033, 0.014, 0.081, 0.005, 0.005, -0.059, -0.015, -0.04, -0.028, 0.022, 0.136, 0.4, 0.456, -0.917, -0.583, 1.0, 0.358, -1.0, 1.0, -1.0, 1.0, 0.174, -0.625, -0.528, 1.0, 1.0, -1.0, -0.174, -0.369, 0.853, 0.206, -1.0, 1.0, 0.894, -1.0, -0.707, 1.0, -0.233, -0.57, 1.0, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 1.0, 0.069, -0.631, 1.0, -0.588, -1.0, 1.0, -0.5, 0.207, 0.174, -0.746, 0.203, 0.074, -0.195, 0.149, 0.007, 0.072, 0.004, 0.072, -0.046, 0.014, -0.028, -0.009, -0.099, 0.143, -0.047, 0.031, 0.083, 0.044, 0.191, -0.299, 0.339, 0.286, -0.55, -0.419, 0.238, -0.252, -0.165, 0.011, -0.05, -0.048, -0.275, -0.136, 0.108, 0.22, -0.086, -0.18, -0.232, 0.078, 0.023, -0.011, -0.071, -0.394, -0.235, 0.416, -0.216, 0.081, 0.274, -0.042, -0.015, -0.347, 0.064, 0.106, 0.068, 0.551, -0.381, 0.268, 0.156, -0.397, 0.27, -0.065, -0.074, 0.184, -0.151, -0.276, 0.406, -0.634, 0.641, -0.515, 0.24, -0.177, -0.041, -0.435, 0.454, -0.99, -0.132, 1.0, -0.455, -1.0, 1.0, -1.0, -1.0, 1.0, -0.6, -1.0, 0.954, -0.251, -1.0, -0.847, 0.709, -1.0, 1.0, 0.264, 0.672, -0.5, 1.0, -1.0, -0.049, 0.019, -0.216, -0.196, 1.0, -1.0, -1.0, -0.784, 0.44, 0.624, -1.0, 0.658, 1.0, -1.0, 0.821, 0.025, 0.456, -1.0, 1.0, 0.355, 1.0, -0.6, -1.0, 0.303, -0.039, 0.257, 0.006, -1.0, 1.0, 0.103, -0.336, -0.178, 0.821, -0.921, -0.125, 0.139, 0.061, 0.055, 0.072, -0.051, -0.038, -0.013, 0.014, 0.088, -0.039, -0.001, 0.068, -0.038, 0.007, 0.007, -0.018, -0.014, -0.174, 0.389, -0.007, -0.077, 0.035, -0.118, 0.269, -0.727, -0.064, 0.37, -0.295, -0.285, 1.0, -0.229, 0.16, 1.0, -0.529, 0.29, 0.058, 0.103, -0.973, 0.372, -0.716, 0.483, -0.048, -0.885, 1.0, -0.243, -0.128, 0.249, -0.097, 0.12, 0.019, -0.106, -0.018, 0.091, -0.018, 0.001, 0.161, 0.148, -0.106, -0.027, 0.043, 0.065, -0.056, -0.012, 0.023, -0.059, 0.095, -0.302, 0.215, -0.079, -1.0, 1.0, -0.986, -0.713, 0.488, 1.0, -1.0, 1.0, 1.0, -1.0, 1.0, -1.0, 0.219, -1.0, 1.0, -0.409, -0.738, -1.0, -0.253, 1.0, -1.0, 0.557, 0.157, -0.0, -1.0, 1.0, -0.259, -1.0, 1.0, -1.0, -1.0, 1.0, -1.0, 0.675, -0.733, 1.0, -0.92, 0.726, 1.0, -1.0, 0.489, -0.227, -1.0, 1.0, -0.681, -1.0, -0.186, 0.507, -0.733, 0.759, -0.196, 0.322, -0.125, -0.045, -0.08, 0.002, -0.052, 0.075, 0.038, -0.004, 0.019, -0.026, -0.045, 0.019, 0.05, 0.058, -0.012, -0.026, -0.025, -0.025, -0.013, -0.017, 0.032, 0.174, -0.038, 0.015, -0.004, 0.12, -0.109, 0.162, 0.23, -0.222, 0.173, -0.235, -0.049, 0.143, 0.053, 0.081, 0.032, -0.487, 0.231, -0.077, -0.133, -0.003, 0.156, -0.031, -0.328, 0.213, -0.134, 0.402, -0.125, -0.243, -0.089, 0.786, -0.665, 0.176, 0.776, -0.201, -0.038, 0.133, 1.0, -0.353, 0.437, 0.148, 0.1, 0.348, 0.348, -0.006, -0.083, -0.042, 0.096, 0.037, 0.033, 0.165, -0.196, -0.843, -0.768, 0.046, 0.255, -0.055, 0.014, 0.05, -0.043, 0.6, -1.0, -0.394, 0.334, 0.038, -1.0, 1.0, -1.0, -1.0, 1.0, -0.335, -1.0, -1.0, 1.0, 0.571, -0.182, -1.0, 0.026, -1.0, 1.0, -1.0, -0.369, 1.0, -1.0, -1.0, 0.316, -1.0, 0.53, -0.354, -1.0, -0.485, -0.074, -1.0, 0.726, 0.133, 0.704, 1.0, -1.0, 0.819, 0.772, -1.0, 1.0, -1.0, 1.0, -1.0, 0.859, -1.0, 0.184, -0.246, -0.055, 0.116, 0.095, -0.022, 0.085, -0.003, 0.149, 0.072, 0.105, -0.021, -0.024, -0.113, -0.028, -0.059, 0.064, 0.014, 0.033, 0.004, 0.001, -0.022, -0.025];
const N_SAMPLES = emgDataL.length;

let idxL = 0;
let idxR = 0;

// ══════════════════════════════════════════════════════
// MODELO NEURONAL: 9 percepción × 2 brazos → Σ → WTA
// ══════════════════════════════════════════════════════
const TAU   = [0.05,0.10,0.15,0.20,0.25,0.30,0.40,0.55,0.70];
const GAIN  = [2.0, 1.8, 1.6, 1.4, 1.2, 1.0, 0.9, 0.8, 0.7];
const W_PERCEP = [0.15,0.14,0.13,0.12,0.11,0.10,0.09,0.08,0.07];
const N_PERCEP = 9;
const WTA_INHIBICION = 1.5;

let percepL = new Array(N_PERCEP).fill(0);
let percepR = new Array(N_PERCEP).fill(0);
let acumL=0, acumR=0, wtaL=0, wtaR=0;

function activacionPercep(x,tau,gain){
  if(x<=tau) return 0;
  return Math.min(1,(x-tau)*gain);
}
function calcAcumulativa(arr){
  let s=0;
  for(let i=0;i<N_PERCEP;i++) s+=arr[i]*W_PERCEP[i];
  return 1/(1+Math.exp(-8*(s-0.3)));
}
function forwardRed(fL,fR){
  for(let i=0;i<N_PERCEP;i++){
    percepL[i]=activacionPercep(fL,TAU[i],GAIN[i]);
    percepR[i]=activacionPercep(fR,TAU[i],GAIN[i]);
  }
  acumL=calcAcumulativa(percepL);
  acumR=calcAcumulativa(percepR);
  wtaL=Math.max(0, acumL - WTA_INHIBICION*acumR);
  wtaR=Math.max(0, acumR - WTA_INHIBICION*acumL);
}

// ══════════════════════════════════════════════════════
// ESTADO EMG REAL Y PROCESAMIENTO
// ══════════════════════════════════════════════════════
let activeL=false, activeR=false;
const BUF=80;
let rawLB=new Array(BUF).fill(0), rawRB=new Array(BUF).fill(0);
let rectLB=new Array(BUF).fill(0),rectRB=new Array(BUF).fill(0);
let filtLB=new Array(BUF).fill(0),filtRB=new Array(BUF).fill(0);
let filtPL=0, filtPR=0;

// NUEVO: Parámetros del Filtro Detector de Envolvente y Ganancia
const GAIN_EMG = 2.5; // Amplificar la señal pequeña para aprovechar la red neuronal a full
const ALPHA_ATTACK = 0.35; // Rápida subida a los picos
const ALPHA_RELEASE = 0.04; // Lenta bajada (envolvente suave)

// ══════════════════════════════════════════════════════
// PALANCAS TOGGLE (switch)
// ══════════════════════════════════════════════════════
function setupLever(slotId, handleId, trackId, statusId, side){
  const slot   = document.getElementById(slotId);
  const handle = document.getElementById(handleId);
  const track  = document.getElementById(trackId);
  const status = document.getElementById(statusId);

  const MAX_TOP = 72; // abajo = OFF
  const MIN_TOP = 0;  // arriba = ON
  let isOn = false;

  function setOn(on){
    isOn = on;
    handle.style.transition = 'top 0.25s ease, box-shadow 0.25s';
    handle.style.top = on ? MIN_TOP + 'px' : MAX_TOP + 'px';
    slot.classList.toggle('active', on);
    track.classList.toggle('active', on);
    handle.classList.toggle('active', on);
    status.textContent = on ? 'ON' : 'OFF';
    if(side==='L'){ 
      activeL=on; 
      if(!on) idxL = 0; // REINICIAR AL APAGAR COMO SE PIDIÓ
    }
    else { 
      activeR=on; 
      if(!on) idxR = 0; // REINICIAR AL APAGAR COMO SE PIDIÓ 
    }
  }

  // Toggle con click o touch
  function toggle(e){ e.preventDefault(); e.stopPropagation(); setOn(!isOn); }

  slot.addEventListener('click',   toggle);
  handle.addEventListener('click', toggle);
  slot.addEventListener('touchend',   toggle, {passive:false});
  handle.addEventListener('touchend', toggle, {passive:false});

  // Inicializar abajo (OFF)
  handle.style.top = MAX_TOP + 'px';
}

setupLever('slotL','handleL','trackL','statusL','L');
setupLever('slotR','handleR','trackR','statusR','R');

// ══════════════════════════════════════════════════════
// CANVASES & ANIMACIONES
// ══════════════════════════════════════════════════════
const cvRaw  =document.getElementById('canvasRaw');
const cvRect =document.getElementById('canvasRect');
const cvFilt =document.getElementById('canvasFilt');
const cvNN   =document.getElementById('canvasNN');
const cvRobot=document.getElementById('canvasRobot');
const cvScan =document.getElementById('scannerCanvas');

function resizeAll(){
  [cvRaw,cvRect,cvFilt].forEach(c=>{c.width=c.offsetWidth;});
  cvNN.width=cvNN.offsetWidth; cvRobot.width=cvRobot.offsetWidth;
}
resizeAll(); window.addEventListener('resize',resizeAll);

function drawSig(canvas,dL,dR,cL,cR){
  const ctx=canvas.getContext('2d');
  const w=canvas.width,h=canvas.height;
  ctx.fillStyle='#050810'; ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='rgba(20,40,70,0.7)'; ctx.lineWidth=1;
  for(let i=1;i<4;i++){ctx.beginPath();ctx.moveTo(0,h*i/4);ctx.lineTo(w,h*i/4);ctx.stroke();}
  drawLine(ctx,dL,w,h,cL); drawLine(ctx,dR,w,h,cR);
}
function drawLine(ctx,data,w,h,color){
  ctx.beginPath(); ctx.strokeStyle=color; ctx.lineWidth=1.5;
  const s=w/(data.length-1);
  data.forEach((v,i)=>{const x=i*s,y=h-v*h*0.88-h*0.04; i===0?ctx.moveTo(x,y):ctx.lineTo(x,y);});
  ctx.stroke();
}

function drawScanner(){
  const ctx = cvScan.getContext('2d');
  const w = cvScan.width, h=cvScan.height, cx=w/2, cy=h/2;
  ctx.fillStyle = 'rgba(6, 8, 16, 0.4)';
  ctx.fillRect(0,0,w,h);
  
  // Anillos estáticos
  ctx.strokeStyle='rgba(30,40,70,0.5)'; ctx.lineWidth=1;
  [20, 40, 60].forEach(r => { ctx.beginPath(); ctx.arc(cx,cy,r,0,Math.PI*2); ctx.stroke(); });
  
  // Elementos activos basados en EMG
  const rL = 20 + filtPL * 30;
  const rR = 20 + filtPR * 30;
  
  ctx.strokeStyle='rgba(0,255,224,0.6)'; ctx.lineWidth=2;
  ctx.beginPath(); ctx.arc(cx,cy,rL,Math.PI,Math.PI*2); ctx.stroke();
  
  ctx.strokeStyle='rgba(0,255,150,0.6)';
  ctx.beginPath(); ctx.arc(cx,cy,rR,0,Math.PI); ctx.stroke();
  
  // Centro
  if (robotState === 'forward') {
    ctx.fillStyle = `rgba(255, 200, 0, ${0.4 + Math.random()*0.5})`;
    ctx.beginPath(); ctx.arc(cx,cy, 10 + Math.random()*5, 0, Math.PI*2); ctx.fill();
    ctx.strokeStyle='rgba(255,200,0,0.8)';
    ctx.strokeRect(cx-20,cy-20,40,40); // Target lock
  } else if(filtPL > 0 || filtPR > 0) {
    ctx.fillStyle = `rgba(0, 255, 255, ${0.2 + (filtPL+filtPR)*0.2})`;
    ctx.beginPath(); ctx.arc(cx,cy, 8, 0, Math.PI*2); ctx.fill();
  }
}

// ── Red Neuronal Visual ── (mismo de la plantilla original con color ajustado)
function drawNN(){
  const ctx=cvNN.getContext('2d');
  const w=cvNN.width,h=cvNN.height;
  ctx.fillStyle='#080d18'; ctx.fillRect(0,0,w,h);
  const xP=w*0.18, xA=w*0.58, xW=w*0.88;
  const topG=(i)=>h*0.08+i*(h*0.42/9);
  const botG=(i)=>h*0.52+i*(h*0.42/9);
  const yAL=h*0.25, yAR=h*0.72;
  const rP=Math.min(9,w/28), rA=Math.min(16,w/18), rW=Math.min(14,w/20);

  for(let i=0;i<N_PERCEP;i++){
    const y=topG(i)+rP, s=percepL[i];
    ctx.beginPath(); ctx.strokeStyle=`rgba(0,255,224,${0.06+s*0.5})`; ctx.lineWidth=0.5+s*2;
    ctx.moveTo(xP+rP,y); ctx.lineTo(xA,yAL); ctx.stroke();
  }
  for(let i=0;i<N_PERCEP;i++){
    const y=botG(i)+rP, s=percepR[i];
    ctx.beginPath(); ctx.strokeStyle=`rgba(0,255,150,${0.06+s*0.5})`; ctx.lineWidth=0.5+s*2;
    ctx.moveTo(xP+rP,y); ctx.lineTo(xA,yAR); ctx.stroke();
  }
  if(acumL>0.1||acumR>0.1){
    ctx.beginPath(); ctx.strokeStyle=`rgba(255,60,80,${0.3+Math.abs(acumL-acumR)*0.5})`;
    ctx.lineWidth=1.5; ctx.setLineDash([3,3]);
    ctx.moveTo(xA,yAL); ctx.lineTo(xA,yAR); ctx.stroke(); ctx.setLineDash([]);
  }
  [[yAL,yAL,acumL,wtaL,'#00ffe0'],[yAR,yAR,acumR,wtaR,'#00ff96']].forEach(([ya,yw,a,wt,col])=>{
    const s=Math.max(a,wt), rgb=col==='#00ffe0'?'0,255,224':'0,255,150';
    ctx.beginPath(); ctx.strokeStyle=`rgba(${rgb},${0.1+s*0.7})`; ctx.lineWidth=1+s*2;
    ctx.moveTo(xA+rA,ya); ctx.lineTo(xW-rW,yw); ctx.stroke();
  });
  for(let i=0;i<N_PERCEP;i++) drawNeuron(ctx,xP,topG(i)+rP,rP,percepL[i],'#00ffe0',`τ${i+1}`);
  for(let i=0;i<N_PERCEP;i++) drawNeuron(ctx,xP,botG(i)+rP,rP,percepR[i],'#00ff96',`τ${i+1}`);
  drawNeuron(ctx,xA,yAL,rA,acumL,'#00ffe0','ΣL');
  drawNeuron(ctx,xA,yAR,rA,acumR,'#00ff96','ΣR');
  drawNeuron(ctx,xW,yAL,rW,wtaL,wtaL>wtaR?'#ffc800':'#304060','WL');
  drawNeuron(ctx,xW,yAR,rW,wtaR,wtaR>wtaL?'#ffc800':'#304060','WR');
  ctx.font='bold 8px Courier New'; ctx.textAlign='center'; ctx.textBaseline='bottom';
  ctx.fillStyle='#00ffe0'; ctx.fillText('PERCEP',xP,h-2);
  ctx.fillStyle='#ffc800'; ctx.fillText('Σ ACUM',xA,h-2);
  ctx.fillStyle='#ff9000'; ctx.fillText('WTA',xW,h-2);
  ctx.font='8px Courier New'; ctx.textAlign='left';
  ctx.fillStyle='rgba(0,255,224,0.6)'; ctx.fillText('IZQ ×9',2,topG(4));
  ctx.fillStyle='rgba(0,255,150,0.6)'; ctx.fillText('DER ×9',2,botG(4));
}

function drawNeuron(ctx,x,y,r,v,baseColor,label){
  const rgb=baseColor==='#00ffe0'?'0,255,224':baseColor==='#00ff96'?'0,255,150':baseColor==='#ffc800'?'255,200,0':'48,64,96';
  const grd=ctx.createRadialGradient(x,y,0,x,y,r*2.2);
  grd.addColorStop(0,`rgba(${rgb},${0.25*v})`); grd.addColorStop(1,'rgba(0,0,0,0)');
  ctx.fillStyle=grd; ctx.beginPath(); ctx.arc(x,y,r*2.2,0,Math.PI*2); ctx.fill();
  ctx.beginPath(); ctx.arc(x,y,r,0,Math.PI*2);
  ctx.fillStyle=`rgba(${rgb},${0.15+v*0.85})`; ctx.fill();
  ctx.strokeStyle=`rgba(${rgb},0.8)`; ctx.lineWidth=1; ctx.stroke();
  if(r>=9){
    ctx.fillStyle='rgba(255,255,255,0.9)';
    ctx.font=`bold ${Math.max(6,r*0.55)}px Courier New`;
    ctx.textAlign='center'; ctx.textBaseline='middle';
    ctx.fillText(v.toFixed(2),x,y);
  }
  ctx.fillStyle=`rgba(${rgb},0.6)`;
  ctx.font=`${Math.max(6,r*0.5)}px Courier New`;
  ctx.textAlign='center'; ctx.textBaseline='top';
  ctx.fillText(label,x,y+r+2);
}

// ── Robot ──
let robotAngle=0,wheelRot=0,animT=0,robotState='idle';

function drawRobot(){
  const ctx=cvRobot.getContext('2d');
  const w=cvRobot.width,h=cvRobot.height;
  ctx.fillStyle='#0a0f1e'; ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='rgba(25,40,70,0.5)'; ctx.lineWidth=1;
  for(let x=0;x<w;x+=28){ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,h);ctx.stroke();}
  for(let y=0;y<h;y+=28){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke();}
  const cx=w/2,cy=h/2;
  animT+=0.07;
  const al=100+80*Math.abs(Math.sin(animT*2));
  if(robotState==='forward'){
    ctx.strokeStyle=`rgba(255,200,0,${al/255})`; ctx.lineWidth=3;
    [-14,0,14].forEach(ox=>{ctx.beginPath();ctx.moveTo(cx+ox,cy-85);ctx.lineTo(cx+ox,cy-58);ctx.stroke();});
    arrowHead(ctx,cx,cy-85,0,'rgba(255,200,0,0.85)');
  }else if(robotState==='left'){
    ctx.strokeStyle=`rgba(0,255,224,${al/255})`; ctx.lineWidth=3;
    ctx.beginPath();ctx.arc(cx,cy,68,Math.PI*0.55,Math.PI*1.1);ctx.stroke();
    arrowHead(ctx,cx-48,cy-38,-42,'rgba(0,255,224,0.85)');
  }else if(robotState==='right'){
    ctx.strokeStyle=`rgba(0,255,150,${al/255})`; ctx.lineWidth=3;
    ctx.beginPath();ctx.arc(cx,cy,68,Math.PI*(-0.1),Math.PI*(-0.55));ctx.stroke();
    arrowHead(ctx,cx+48,cy-38,42,'rgba(0,255,150,0.85)');
  }
  ctx.save(); ctx.translate(cx,cy); ctx.rotate(robotAngle*Math.PI/180);
  const bw=50,bh=68;
  ctx.fillStyle='rgba(0,0,0,0.35)'; rrect(ctx,-bw/2+3,-bh/2+3,bw,bh,7); ctx.fill();
  const g=ctx.createLinearGradient(-bw/2,-bh/2,bw/2,bh/2);
  g.addColorStop(0,'#304070');g.addColorStop(0.5,'#1e3058');g.addColorStop(1,'#122040');
  ctx.fillStyle=g; ctx.strokeStyle='rgba(70,110,200,0.8)'; ctx.lineWidth=2;
  rrect(ctx,-bw/2,-bh/2,bw,bh,7); ctx.fill(); ctx.stroke();
  ctx.fillStyle='#00ffe0';
  ctx.beginPath();ctx.moveTo(0,-bh/2-11);ctx.lineTo(-7,-bh/2+2);ctx.lineTo(7,-bh/2+2);ctx.closePath();ctx.fill();
  ctx.fillStyle='#243c80'; ctx.strokeStyle='rgba(30,100,255,0.7)'; ctx.lineWidth=1;
  ctx.beginPath();ctx.arc(0,0,15,0,Math.PI*2);ctx.fill();ctx.stroke();
  ctx.strokeStyle='rgba(0,255,224,0.5)'; ctx.lineWidth=1;
  ctx.beginPath();ctx.moveTo(-10,0);ctx.lineTo(10,0);ctx.moveTo(0,-10);ctx.lineTo(0,10);ctx.stroke();
  wheel(ctx,-bw/2-10,-13,wtaL); wheel(ctx,bw/2-2,-13,wtaR);
  ctx.restore();
}

function wheel(ctx,x,y,spd){
  const c=spd>0.3?'#00cc60':'#2a3c60';
  ctx.fillStyle=c; rrect(ctx,x,y,12,26,3); ctx.fill();
  ctx.strokeStyle='rgba(0,0,0,0.5)'; ctx.lineWidth=2;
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
  idle:    {txt:'STANDBY',    col:'#304060',rs:'● STANDBY',    rc:'#304060'},
  left:    {txt:'IZQ GANA ◀',col:'#00ffe0',rs:'◀ GIRANDO IZQ',rc:'#00ffe0'},
  right:   {txt:'DER GANA ▶',col:'#00ff96',rs:'▶ GIRANDO DER',rc:'#00ff96'},
  forward: {txt:'EMPATE ▲',  col:'#ffc800',rs:'▲ AVANZANDO',  rc:'#ffc800'},
};

function actualizarDecision(){
  const haySenal=filtPL>0.05||filtPR>0.05;
  if(!haySenal){
    robotState='idle';
  }else if(wtaL<0.05&&wtaR<0.05){
    robotState=(acumL>0.2&&acumR>0.2)?'forward':'idle';
  }else if(wtaL>=wtaR){
    robotState='left';
  }else{
    robotState='right';
  }
  const d=DEC[robotState];
  const dtxt=document.getElementById('decisionText');
  dtxt.textContent=d.txt; dtxt.style.color=d.col;
  dtxt.style.textShadow=robotState!=='idle'?`0 0 12px ${d.col}88`:'none';
  document.getElementById('dbarL').style.width=(acumL*100)+'%';
  document.getElementById('dbarR').style.width=(acumR*100)+'%';
  const delta=Math.abs(acumL-acumR);
  document.getElementById('dbarD').style.width=(delta*100)+'%';
  document.getElementById('dvalL').textContent=acumL.toFixed(2);
  document.getElementById('dvalR').textContent=acumR.toFixed(2);
  document.getElementById('dvalD').textContent=delta.toFixed(2);
  const rs=document.getElementById('robotState');
  rs.textContent=d.rs; rs.style.color=d.rc;
  if(robotState==='left')   {robotAngle-=2.2;wheelRot+=3;}
  else if(robotState==='right')  {robotAngle+=2.2;wheelRot+=3;}
  else if(robotState==='forward'){wheelRot+=4;}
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

// ── Flow bar ──
let flowStep=0;
function updateFlow(on){
  document.querySelectorAll('.flow-item').forEach((el,i)=>el.classList.toggle('active',on&&i<=flowStep));
  if(on) flowStep=(flowStep+1)%7; else flowStep=0;
}

// ── Tick 20 FPS (50ms) ──
setInterval(()=>{
  
  // 1. Obtener datos RAW desde el ARRAY si está activo
  let sL = 0, sR = 0;
  if(activeL){
    sL = emgDataL[idxL];
    idxL = (idxL + 1) % N_SAMPLES;
  }
  if(activeR){
    sR = emgDataR[idxR];
    idxR = (idxR + 1) % N_SAMPLES;
  }

  // 2. Rectificación (ABS) y ganancia (P90)
  const rL = Math.abs(sL) * GAIN_EMG;
  const rR = Math.abs(sR) * GAIN_EMG;

  // 3. ENVELOPE FOLLOWER (Reemplaza el simple Low-Pass)
  // Attack rápido, Release lento para mantener los picos
  if(rL > filtPL) {
    filtPL = ALPHA_ATTACK * rL + (1 - ALPHA_ATTACK) * filtPL;
  } else {
    filtPL = ALPHA_RELEASE * rL + (1 - ALPHA_RELEASE) * filtPL;
  }
  
  if(rR > filtPR) {
    filtPR = ALPHA_ATTACK * rR + (1 - ALPHA_ATTACK) * filtPR;
  } else {
    filtPR = ALPHA_RELEASE * rR + (1 - ALPHA_RELEASE) * filtPR;
  }

  // Asegurar límites [0, 1]
  filtPL = Math.min(1.0, filtPL);
  filtPR = Math.min(1.0, filtPR);

  document.getElementById('valL').textContent=filtPL.toFixed(2);
  document.getElementById('valR').textContent=filtPR.toFixed(2);
  document.getElementById('barL').style.width=(filtPL*100)+'%';
  document.getElementById('barR').style.width=(filtPR*100)+'%';

  // Animaciones Músculos (Scale)
  document.getElementById('bicepL').style.transform = `scaleX(${1 + filtPL*0.4}) scaleY(${1 + filtPL*0.3})`;
  document.getElementById('bicepR').style.transform = `scaleX(${1 + filtPR*0.4}) scaleY(${1 + filtPR*0.3})`;
  
  rawLB.push(sL);rawLB.shift(); rawRB.push(sR);rawRB.shift();
  rectLB.push(rL);rectLB.shift(); rectRB.push(rR);rectRB.shift();
  filtLB.push(filtPL);filtLB.shift(); filtRB.push(filtPR);filtRB.shift();

  // Red y Decisión
  forwardRed(filtPL,filtPR);
  drawSig(cvRaw, rawLB, rawRB, 'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');
  drawSig(cvRect,rectLB,rectRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');
  drawSig(cvFilt,filtLB,filtRB,'rgba(0,255,224,0.8)','rgba(0,255,150,0.8)');
  drawScanner();
  drawNN();
  actualizarDecision();
  drawRobot();
  updateFlow(activeL || activeR);

  const cmd=robotState==='forward'?'adelante':robotState==='left'?'izquierda':robotState==='right'?'derecha':'stop';
  enviarCarrito(cmd);
},50);
</script></body></html>

)rawliteral";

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

  IPAddress gateway=WiFi.gatewayIP();
  IPAddress subnet=WiFi.subnetMask();
  IPAddress ipFija(gateway[0],gateway[1],gateway[2],200);
  IPAddress dns(8,8,8,8);
  WiFi.disconnect();delay(500);
  WiFi.config(ipFija,gateway,subnet,dns);
  WiFi.begin(ssid,password);
  while(WiFi.status()!=WL_CONNECTED){delay(500);Serial.print(".");}

  Serial.println("\n✓ Conectado!");
  Serial.print("Control:      http://"); Serial.println(WiFi.localIP());
  Serial.print("Neurocontrol: http://"); Serial.print(WiFi.localIP()); Serial.println("/neuro");
  Serial.print("EMG Real:     http://"); Serial.print(WiFi.localIP()); Serial.println("/EMG");

  server.on("/", HTTP_GET, [](){
    server.sendHeader("Access-Control-Allow-Origin","*");
    server.send_P(200,"text/html",PAGINA_CONTROL);
  });
  server.on("/neuro", HTTP_GET, [](){
    server.sendHeader("Access-Control-Allow-Origin","*");
    server.send_P(200,"text/html",PAGINA_NEURO);
  });

  server.on("/EMG", HTTP_GET, [](){
    server.sendHeader("Access-Control-Allow-Origin","*");
    server.send_P(200,"text/html",PAGINA_EMG_REAL);
  });

  server.on("/adelante",  HTTP_GET, []{ handleComando("adelante"); });
  server.on("/atras",     HTTP_GET, []{ handleComando("atras"); });
  server.on("/izquierda", HTTP_GET, []{ handleComando("izquierda"); });
  server.on("/derecha",   HTTP_GET, []{ handleComando("derecha"); });
  server.on("/stop",      HTTP_GET, []{ handleComando("stop"); });

  server.begin();
}

void loop() {
  server.handleClient();
  if(estadoActual!="stop"&&(millis()-tiempoUltimoComando>TIMEOUT_MS)){
    motorStop();
  }
}