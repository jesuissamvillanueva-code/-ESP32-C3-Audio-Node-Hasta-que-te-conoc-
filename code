#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Preferences.h>

#include "AudioFileSourceLittleFS.h"
#include "AudioGeneratorMP3.h"
#include "AudioGeneratorWAV.h"
#include "AudioOutputI2S.h"

// ===== CONFIGURACION WI-FI LOCAL (IP FIJA, SIN INTERNET) =====
const char* AP_SSID = "";
const char* AP_PASS = ""; // Minimo 8 caracteres obligatorios en WPA2

IPAddress AP_IP(192, 168, 4, 1);
IPAddress AP_GATEWAY(192, 168, 4, 1);
IPAddress AP_SUBNET(255, 255, 255, 0);

// ===== PINES I2S (ESP32-C3 SuperMini -> MAX98357A) =====
#define I2S_BCLK 5
#define I2S_LRC  6
#define I2S_DOUT 7

// ===== TIEMPOS DE ARRANQUE Y FADE-IN =====
const unsigned long BOOT_DELAY_MS = 3000;  // Espera 3 segundos al conectar
const unsigned long FADE_IN_MS    = 4000;  // Sube el volumen suavemente en 4 s

// ===== OBJETOS GLOBALES =====
WebServer server(80);
Preferences prefs;

AudioFileSourceLittleFS *audioFile = nullptr;
AudioGeneratorMP3 *mp3 = nullptr;
AudioGeneratorWAV *wav = nullptr;
AudioOutputI2S *out = nullptr;

File uploadFile;
bool uploadError = false;

String mainTrack = "";
String currentTrack = "";
bool isPlaying = false;
bool radioMode = false;
int volumePercent = 60;

unsigned long bootMillis = 0;
bool bootAutoPlayDone = false;

bool fadingIn = false;
unsigned long fadeStartMillis = 0;
unsigned long lastFadeStep = 0;

// ===== INTERFAZ HTML5 EMBEBIDA =====
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#09090d">
<title>Hasta que te conocí | ESP32 Audio Node</title>
<style>
:root{
  --bg:#08090d;--panel:rgba(15,17,23,.94);--panel2:#11141b;
  --line:#292b35;--red:#ff304f;--red2:#b90f31;--white:#f1f2f6;
  --muted:#9295a1;--green:#4cdb91;--shadow:0 18px 55px #0009;
}
*{box-sizing:border-box}
body{margin:0;min-height:100vh;background:
 radial-gradient(ellipse at 55% 20%,#28101a 0,transparent 35%),
 radial-gradient(ellipse at 90% 80%,#17101a 0,transparent 35%),var(--bg);
 color:var(--white);font-family:Inter,Segoe UI,Arial,sans-serif}
button,input,select{font:inherit}
button{cursor:pointer}
.hidden{display:none!important}
.welcome{position:fixed;inset:0;z-index:20;display:grid;place-items:center;
 padding:22px;background:rgba(3,4,7,.88);backdrop-filter:blur(13px)}
.welcome-box{width:min(440px,100%);padding:34px 30px 28px;text-align:center;
 background:linear-gradient(145deg,#171920,#0c0e13);border:1px solid #38313a;
 border-radius:13px;box-shadow:0 0 0 1px #ff304f18,var(--shadow);position:relative;overflow:hidden}
.welcome-box:before{content:"";position:absolute;top:0;left:12%;right:12%;height:2px;
 background:linear-gradient(90deg,transparent,var(--red),transparent);box-shadow:0 0 18px var(--red)}
.heart-mark{font-size:28px;color:var(--red);text-shadow:0 0 20px #ff304f88}
.welcome-kicker{margin:13px 0 7px;color:var(--red);font:11px ui-monospace,monospace;letter-spacing:3px}
.welcome h1{font-family:Georgia,serif;font-weight:500;font-size:clamp(30px,7vw,42px);
 letter-spacing:-1px;margin:0 0 10px}
.welcome p{color:#aeb0ba;font-size:13px;line-height:1.65;margin:0 auto 22px;max-width:320px}
.welcome input{width:100%;padding:13px 14px;color:#fff;background:#090b10;
 border:1px solid #353743;border-radius:6px;outline:none;text-align:center}
.welcome input:focus{border-color:var(--red);box-shadow:0 0 0 3px #ff304f18}
.enter{width:100%;margin-top:12px;padding:13px;border:0;border-radius:6px;
 color:#fff;font-weight:700;letter-spacing:1px;background:linear-gradient(100deg,#b90f31,#ff304f);
 box-shadow:0 7px 24px #ff304f30}
.welcome-note{font:10px ui-monospace,monospace;color:#6f727d;margin-top:17px;letter-spacing:1px}
.shell{width:min(1320px,100%);margin:auto;padding:24px 24px 34px}
.topbar{display:flex;justify-content:space-between;align-items:center;gap:20px;
 border-bottom:1px solid var(--line);padding:5px 0 19px;margin-bottom:19px}
.brand{display:flex;align-items:center;gap:13px}
.brand-icon{width:42px;height:42px;border:1px solid #6f1b30;border-radius:9px;
 display:grid;place-items:center;color:var(--red);font-size:21px;background:#200d15}
.brand-title{font:700 15px ui-monospace,monospace;letter-spacing:1.2px}
.brand-title span{color:var(--red)}
.brand-sub{font:10px ui-monospace,monospace;color:var(--muted);margin-top:5px}
.connection{font:11px ui-monospace,monospace;color:var(--green);border:1px solid #24533e;
 background:#0d1b16;padding:9px 12px;border-radius:20px;white-space:nowrap}
.connection:before{content:"●";margin-right:8px}
.layout{display:grid;grid-template-columns:205px minmax(0,1fr);gap:17px}
.sidebar,.panel{background:var(--panel);border:1px solid var(--line);
 box-shadow:var(--shadow);border-radius:9px}
.sidebar{padding:15px 10px;display:flex;flex-direction:column;min-height:650px}
.side-label{font:10px ui-monospace,monospace;color:#666b78;letter-spacing:2px;padding:8px 10px 13px}
.nav{display:flex;align-items:center;gap:11px;padding:12px 11px;margin:3px 0;
 border:1px solid transparent;border-radius:5px;color:#aeb1bc;font-size:12px;text-decoration:none}
.nav b{width:18px;text-align:center;color:#818591;font-size:15px}
.nav.active{color:#ff526a;background:linear-gradient(90deg,#37101c,#1b1119);
 border-color:#672033}
.nav.active b{color:var(--red)}
.device{margin-top:auto;padding:13px 10px;border-top:1px solid var(--line);
 color:#a7aab4;font:10px ui-monospace,monospace;line-height:1.8}
.device strong{color:#eee;font-size:11px}
.content{min-width:0;display:grid;grid-template-columns:minmax(0,1.45fr) minmax(270px,.85fr);gap:15px}
.maincol,.rightcol{display:flex;flex-direction:column;gap:15px;min-width:0}
.panel{padding:17px}
.panel-head{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}
.panel-title{font:11px ui-monospace,monospace;letter-spacing:1.4px;text-transform:uppercase;color:#c6c8d0}
.panel-title i{font-style:normal;color:var(--red);margin-right:8px}
.mini{font:10px ui-monospace,monospace;color:var(--muted)}
button.action{border:1px solid #393b46;color:#e9eaf0;background:#171a22;
 padding:8px 11px;border-radius:5px;font-size:11px}
button.action:hover{border-color:var(--red);color:#fff}
button.red{background:linear-gradient(100deg,#a90e2d,#f52e4d);border-color:#e92a49;color:#fff}
button.green{border-color:#286a4b;color:var(--green)}
button:disabled{opacity:.35;cursor:not-allowed}
.mapbox{height:205px;position:relative;overflow:hidden;border:1px solid #252630;
 border-radius:6px;background:
 radial-gradient(ellipse at 50% 48%,#25101a 0,transparent 64%),
 linear-gradient(180deg,#0a0c12,#0d0f15)}
.mapbox:before{content:"";position:absolute;inset:0;opacity:.2;background-image:
 linear-gradient(#6b2635 1px,transparent 1px),linear-gradient(90deg,#6b2635 1px,transparent 1px);
 background-size:32px 32px;mask-image:linear-gradient(90deg,transparent,#000,transparent)}
.world{position:absolute;width:100%;height:100%;inset:0}
.world path{fill:#b7193c;stroke:#ff4965;stroke-width:1.1;opacity:.83;
 filter:drop-shadow(0 0 5px #f12a50)}
.map-caption{position:absolute;left:13px;top:12px;font:9px ui-monospace,monospace;
 letter-spacing:1.5px;color:#d2a4ae}
.map-live{position:absolute;right:13px;bottom:12px;color:var(--green);
 font:9px ui-monospace,monospace}
.player{display:grid;grid-template-columns:62px minmax(0,1fr);gap:14px;align-items:center;margin-top:15px}
.play-circle{width:58px;height:58px;border:1px solid var(--red);border-radius:50%;
 color:#fff;background:#210d16;box-shadow:0 0 18px #ff304f26;font-size:19px}
.now-label{font:10px ui-monospace,monospace;color:var(--red);letter-spacing:1px;margin-bottom:5px}
.track-title{font-size:17px;font-weight:650;overflow-wrap:anywhere}
.track-meta{font:10px ui-monospace,monospace;color:var(--muted);margin-top:5px}
.player-bottom{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-top:7px}
.library-list{display:flex;flex-direction:column}
.track-row{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:8px;align-items:center;
 border-top:1px solid #252832;padding:11px 2px}
.track-name{font-size:12px;overflow-wrap:anywhere}
.track-size{font:10px ui-monospace,monospace;color:var(--muted);margin-top:4px}
.track-buttons{display:flex;gap:5px}
.track-buttons button{width:29px;height:28px;padding:0;font-size:12px}
.storage-line{height:4px;background:#282b34;margin:12px 0 5px}
.storage-fill{height:100%;width:0;background:linear-gradient(90deg,#a70f30,var(--red));transition:width .3s}
.setting{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:8px 0}
.setting+.setting{border-top:1px solid #252832}
.setting-name{font-size:12px;color:#c7c9d1}
.setting-value{font:11px ui-monospace,monospace;color:#fff}
.toggle{width:42px;height:22px;border:1px solid #555;background:#252832;border-radius:20px;padding:2px}
.toggle:after{content:"";display:block;width:16px;height:16px;background:#aaa;border-radius:50%;transition:.2s}
.toggle.on{background:#541326;border-color:var(--red)}
.toggle.on:after{transform:translateX(19px);background:var(--red);box-shadow:0 0 9px var(--red)}
.upload-zone{border:1px dashed #49404a;border-radius:6px;padding:19px 12px;text-align:center;
 background:#0c0e14}
.upload-zone input{width:100%;font-size:10px;color:var(--muted);margin:7px 0 13px}
.upload-zone input::file-selector-button{background:#1b1d26;color:#eee;border:1px solid #41434d;
 padding:7px 9px;border-radius:4px;margin-right:8px}
.upload-zone .action{width:100%;padding:11px}
.mobile-player{width:100%;height:38px;margin-top:12px}
.local-list{display:flex;flex-direction:column;gap:5px;margin-top:10px;max-height:150px;overflow:auto}
.local-item{display:flex;justify-content:space-between;align-items:center;gap:8px;
 padding:7px 9px;background:#0c0e14;border:1px solid #252832;border-radius:5px;
 font-size:11px;color:#d6d8e0;text-align:left}
.local-item.active{border-color:var(--red);color:#fff;background:#1e0f17}
.footer{font:9px ui-monospace,monospace;color:#626672;letter-spacing:1px;text-align:right;padding:4px}
.toast{min-height:15px;margin-top:9px;color:var(--green);font:10px ui-monospace,monospace}
@media(max-width:900px){
 .shell{padding:16px}.layout{grid-template-columns:1fr}.sidebar{min-height:0;display:block}
 .sidebar nav{display:flex;flex-wrap:wrap}.device{display:none}
 .content{grid-template-columns:1fr 1fr}
}
@media(max-width:620px){
 .shell{padding:12px}.content{grid-template-columns:1fr}
 .sidebar{display:none}.topbar{align-items:flex-start}.connection{font-size:9px}
 .mapbox{height:165px}.panel{padding:14px}
}
</style>
</head>
<body>
<div class="welcome" id="welcome">
  <div class="welcome-box">
    <div class="heart-mark">♥</div>
    <div class="welcome-kicker">ACCESO PRIVADO // AUDIO NODE</div>
    <h1>Hasta que te conocí</h1>
    <p>“Y tú lograste que yo también me lo creyera.”<br>Una experiencia de audio personal.</p>
    <form id="nameForm">
      <input id="userName" maxlength="28" autocomplete="nickname" placeholder="¿Cuál es tu nombre?" required>
      <button class="enter" type="submit">INGRESAR AL SISTEMA →</button>
    </form>
    <div class="welcome-note">ESP32-C3 · LOCAL CONNECTION · 192.168.4.1</div>
  </div>
</div>

<div class="shell">
  <header class="topbar">
    <div class="brand">
      <div class="brand-icon">◉</div>
      <div>
        <div class="brand-title">ESP32-C3 <span>// AUDIO NODE</span></div>
        <div class="brand-sub" id="greeting">HASTA QUE TE CONOCÍ · 192.168.4.1</div>
      </div>
    </div>
    <div class="connection" id="connection">SISTEMA LOCAL</div>
  </header>

  <div class="layout">
    <aside class="sidebar">
      <div class="side-label">NAVEGACIÓN</div>
      <a class="nav active" href="#player"><b>◖</b> Reproductor</a>
      <a class="nav" href="#library"><b>▤</b> Biblioteca</a>
      <a class="nav" href="#upload"><b>⇧</b> Subir audio</a>
      <a class="nav" href="#monitor"><b>▣</b> Monitor móvil</a>
      <div class="device"><strong>ESP32-C3 NODE</strong><br>Audio Studio v2.0<br>WIFI · OFFLINE</div>
    </aside>

    <div class="content">
      <div class="maincol">
        <section class="panel" id="player">
          <div class="panel-head">
            <div class="panel-title"><i>◉</i>01 / Ahora reproduciendo</div>
            <span class="mini" id="playState">STANDBY</span>
          </div>
          <div class="mapbox">
            <div class="map-caption">AUDIO NETWORK // GLOBAL SIGNAL</div>
            <svg class="world" viewBox="0 0 800 260" preserveAspectRatio="xMidYMid meet" aria-hidden="true">
              <g>
                <path d="M65 75 L95 48 145 40 174 55 190 78 177 95 153 100 143 124 120 139 107 166 88 151 78 121 55 105Z"/>
                <path d="M183 145 L211 151 229 176 220 207 205 239 190 221 181 188 165 166Z"/>
                <path d="M330 63 L355 45 391 50 407 67 393 83 370 83 355 103 334 96 318 78Z"/>
                <path d="M355 105 L391 96 417 111 425 145 407 177 395 215 373 205 361 171 342 146 337 121Z"/>
                <path d="M420 70 L453 49 503 43 539 53 572 44 614 57 657 51 697 73 683 94 649 99 632 119 601 116 581 136 553 123 530 145 506 126 478 132 454 111 430 107Z"/>
                <path d="M616 143 L646 134 671 151 662 178 641 192 621 177Z"/>
                <path d="M274 55 L290 49 301 58 292 70 278 69Z"/>
              </g>
              <g fill="#ff4965" opacity=".85">
                <circle cx="130" cy="93" r="2"/><circle cx="150" cy="110" r="2"/><circle cx="201" cy="174" r="2"/>
                <circle cx="375" cy="127" r="2"/><circle cx="392" cy="151" r="2"/><circle cx="505" cy="83" r="2"/>
                <circle cx="557" cy="94" r="2"/><circle cx="610" cy="79" r="2"/><circle cx="640" cy="157" r="2"/>
              </g>
            </svg>
            <div class="map-live">● SEÑAL ACTIVA</div>
          </div>
          <div class="player">
            <button class="play-circle" id="stopMain" title="Detener audio" onclick="stopEsp()">■</button>
            <div>
              <div class="now-label">AUDIO PRINCIPAL</div>
              <div class="track-title" id="currentTrack">Sin reproducción</div>
              <div class="track-meta" id="currentMeta">Selecciona un archivo de la biblioteca</div>
            </div>
          </div>
          <div class="player-bottom">
            <span class="mini" id="playStatus">00:00 · ESP32</span>
            <button class="action red" onclick="stopEsp()">DETENER</button>
          </div>
        </section>

        <section class="panel" id="library">
          <div class="panel-head">
            <div class="panel-title"><i>▤</i>02 / Biblioteca</div>
            <button class="action" onclick="loadFiles()">↻ Actualizar</button>
          </div>
          <div class="mini" id="storageInfo">LEYENDO MEMORIA…</div>
          <div class="storage-line"><div class="storage-fill" id="storageBar"></div></div>
          <div class="library-list" id="trackList"><div class="mini">Cargando archivos…</div></div>
        </section>
      </div>

      <div class="rightcol">
        <section class="panel" id="startup">
          <div class="panel-head">
            <div class="panel-title"><i>⏻</i>03 / Audio de arranque</div>
            <span class="mini">STARTUP AUDIO</span>
          </div>
          <div class="mini" style="line-height:1.7;margin-bottom:12px">
            ELIGE EL ARCHIVO QUE EL ESP32 DEBE REPRODUCIR AUTOMÁTICAMENTE AL ENCENDER.
          </div>
          <select id="startupSelect" style="width:100%;padding:11px;background:#0c0e14;color:#eee;border:1px solid #41434d;border-radius:5px">
            <option value="">Cargando biblioteca…</option>
          </select>
          <button class="action red" id="saveStartup" style="width:100%;margin-top:10px;padding:11px" onclick="saveStartupAudio()">★ DEFINIR COMO AUDIO DE INICIO</button>
          <div class="toast" id="startupStatus" aria-live="polite"></div>
          <div class="mini">El archivo seleccionado quedará marcado como PRINCIPAL.</div>
        </section>

        <section class="panel">
          <div class="panel-head"><div class="panel-title"><i>⌁</i>04 / Ajustes de audio</div></div>
          <div class="setting">
            <span class="setting-name">Modo bucle</span>
            <button class="toggle" id="radioBtn" onclick="toggleRadio()" aria-label="Activar o desactivar bucle"></button>
          </div>
          <div class="setting">
            <span class="setting-name">Volumen</span><span class="setting-value" id="volVal">60%</span>
          </div>
          <input id="volSlider" type="range" min="0" max="100" value="60" style="width:100%;accent-color:var(--red)" oninput="setVol(this.value)">
          <div class="mini" style="margin-top:7px">NIVEL DE SALIDA</div>
        </section>

        <section class="panel" id="upload">
          <div class="panel-head"><div class="panel-title"><i>⇧</i>05 / Subir audio</div><span class="mini">MP3 · WAV</span></div>
          <div class="mini" id="freeLimit">ESPACIO DISPONIBLE: CALCULANDO…</div>
          <form id="uploadForm" class="upload-zone">
            <div style="font-size:23px;color:var(--red)">⇧</div>
            <div class="mini">SELECCIONA UN ARCHIVO</div>
            <input id="fileInput" type="file" accept=".mp3,.wav,audio/mpeg,audio/wav" required>
            <button class="action green" type="submit">GUARDAR EN ESP32</button>
          </form>
          <div class="toast" id="uploadStatus" aria-live="polite"></div>
        </section>

        <section class="panel" id="monitor">
          <div class="panel-head">
            <div class="panel-title"><i>▣</i>06 / Monitor móvil</div>
            <span class="mini">0 KB EN ESP32</span>
          </div>
          <div class="mini" style="line-height:1.6">REPRODUCE AUDIOS DESDE TU CELULAR SIN GASTAR ESPACIO DEL ESP32 (MP3, M4A, AAC, WAV, OGG, FLAC).</div>
          <input id="localFile" type="file" multiple accept="audio/*,.mp3,.m4a,.aac,.wav,.ogg,.flac,.opus,.mp4" style="width:100%;font-size:10px;color:var(--muted);margin-top:12px">
          <div class="mini" id="localNow" style="margin-top:8px;color:#d6d8e0">Sin pista local seleccionada</div>
          <audio id="phonePlayer" class="mobile-player" controls playsinline preload="metadata"></audio>
          <div class="local-list" id="localList"></div>
        </section>
        <div class="footer">HASTA QUE TE CONOCÍ // ESP32-C3 AUDIO NODE</div>
      </div>
    </div>
  </div>
</div>

<script>
let freeBytes=0,volTimer,localQueue=[],localIdx=-1,activeBlobUrl=null;
const $=id=>document.getElementById(id);

$('nameForm').addEventListener('submit',e=>{
  e.preventDefault();
  const name=$('userName').value.trim();
  if(!name)return;
  $('greeting').textContent='BIENVENIDO/A, '+name.toUpperCase()+' · 192.168.4.1';
  $('welcome').classList.add('hidden');
  sessionStorage.setItem('audioNodeName',name);
});
const savedName=sessionStorage.getItem('audioNodeName');
if(savedName){$('greeting').textContent='BIENVENIDO/A, '+savedName.toUpperCase()+' · 192.168.4.1';$('welcome').classList.add('hidden');}

function makeButton(label,title,fn,disabled=false){
  const b=document.createElement('button');b.className='action';b.textContent=label;
  b.title=title;b.disabled=disabled;b.onclick=fn;return b;
}

async function loadFiles(){
 try{
  const res=await fetch('/list');if(!res.ok)throw Error('HTTP '+res.status);
  const data=await res.json();
  freeBytes=Math.max(0,data.total-data.used-16384);
  const pct=data.total?Math.min(100,data.used/data.total*100):0;
  $('storageInfo').textContent=`USADO ${(data.used/1024).toFixed(0)} KB / ${(data.total/1024).toFixed(0)} KB · LIBRE ${(freeBytes/1024).toFixed(0)} KB`;
  $('storageBar').style.width=pct+'%';
  $('freeLimit').textContent=`ESPACIO DISPONIBLE: ${(freeBytes/1024).toFixed(0)} KB`;
  $('connection').textContent='ESP32 CONECTADO';
  $('playState').textContent=data.playing?'REPRODUCIENDO':'STANDBY';
  $('currentTrack').textContent=data.playing?data.current:'Sin reproducción';
  $('currentMeta').textContent=data.playing?'REPRODUCCIÓN EN ESP32':'Selecciona un archivo de la biblioteca';
  $('playStatus').textContent=data.playing?'● AUDIO ACTIVO':'○ SIN AUDIO ACTIVO';
  $('radioBtn').classList.toggle('on',!!data.radio);
  $('volSlider').value=data.vol;$('volVal').textContent=data.vol+'%';

  const list=$('trackList');list.innerHTML='';
  const startupSelect=$('startupSelect');
  const previousSelection=startupSelect.value;
  startupSelect.innerHTML='';

  if(!data.files.length){
   list.innerHTML='<div class="mini">No hay audios guardados todavía. Sube tu audio en el módulo 05.</div>';
   const opt=document.createElement('option');opt.value='';opt.textContent='Sin archivos en memoria';
   startupSelect.appendChild(opt);
   $('startupStatus').textContent='SUBE UN AUDIO PARA DEFINIRLO COMO PRINCIPAL';
   return;
  }

  data.files.forEach(f=>{
   const option=document.createElement('option');
   option.value=f.name;option.textContent=f.name+(f.name===data.main?' · PRINCIPAL':'');
   startupSelect.appendChild(option);
  });
  if(data.main) startupSelect.value=data.main;
  else if(previousSelection && data.files.some(f=>f.name===previousSelection)) startupSelect.value=previousSelection;
  $('startupStatus').textContent=data.main?'AUDIO DE INICIO ACTUAL: '+data.main:'AÚN NO SE HA DEFINIDO UN AUDIO PRINCIPAL';

  data.files.forEach(f=>{
   const main=f.name===data.main,row=document.createElement('div');row.className='track-row';
   const info=document.createElement('div'),nm=document.createElement('div'),sz=document.createElement('div');
   nm.className='track-name';nm.textContent=f.name+(main?'  ★ PRINCIPAL':'');
   sz.className='track-size';sz.textContent=(f.size/1024).toFixed(1)+' KB';info.append(nm,sz);
   const actions=document.createElement('div');actions.className='track-buttons';
   const play=makeButton('▶','Reproducir en ESP32',()=>playOnEsp(f.name));
   const star=makeButton('★','Fijar como principal',()=>setMain(f.name),main);
   const phone=makeButton('▣','Escuchar en móvil',()=>playOnPhone(f.name));
   const del=makeButton('×','Eliminar',()=>delFile(f.name),main);del.style.color='var(--red)';
   actions.append(play,star,phone,del);row.append(info,actions);list.appendChild(row);
  });
 }catch(err){
  $('connection').textContent='SIN CONEXIÓN';
  $('playState').textContent='DESCONECTADO';
  $('currentMeta').textContent='No se pudo comunicar con el ESP32.';
 }
}

async function playOnEsp(name){await fetch('/play?file='+encodeURIComponent(name));loadFiles();}
async function setMain(name){await fetch('/setmain?file='+encodeURIComponent(name));loadFiles();}
async function saveStartupAudio(){
 const name=$('startupSelect').value;
 if(!name){$('startupStatus').textContent='NO HAY ARCHIVOS DISPONIBLES';return;}
 $('startupStatus').textContent='GUARDANDO AUDIO PRINCIPAL…';
 try{
  const res=await fetch('/setmain?file='+encodeURIComponent(name));
  if(!res.ok)throw Error(await res.text());
  $('startupStatus').textContent='✓ AUDIO DE INICIO DEFINIDO: '+name;
  await loadFiles();
 }catch(err){$('startupStatus').textContent='ERROR AL GUARDAR: '+err.message;}
}
async function stopEsp(){await fetch('/stop');loadFiles();}
async function toggleRadio(){await fetch('/radio');loadFiles();}
async function delFile(name){
 if(!confirm('¿Eliminar '+name+'?'))return;
 const res=await fetch('/delete?file='+encodeURIComponent(name),{method:'DELETE'});
 if(!res.ok)alert(await res.text());loadFiles();
}

function playOnPhone(name){
 if(activeBlobUrl){URL.revokeObjectURL(activeBlobUrl);activeBlobUrl=null;}
 localIdx=-1;renderLocalList();
 $('localNow').textContent='Desde ESP32: '+name;
 const p=$('phonePlayer');p.src='/file?name='+encodeURIComponent(name);
 p.play().catch(()=>{});
}

function playLocalIndex(idx){
 if(idx<0||idx>=localQueue.length)return;
 if(activeBlobUrl){URL.revokeObjectURL(activeBlobUrl);activeBlobUrl=null;}
 localIdx=idx;
 const file=localQueue[idx];
 activeBlobUrl=URL.createObjectURL(file);
 $('localNow').textContent='Local: '+file.name;
 const p=$('phonePlayer');p.src=activeBlobUrl;
 p.play().catch(()=>{});
 renderLocalList();
}

function renderLocalList(){
 const box=$('localList');box.innerHTML='';
 localQueue.forEach((f,i)=>{
  const b=document.createElement('button');
  b.type='button';b.className='local-item'+(i===localIdx?' active':'');
  b.textContent=(i===localIdx?'▶ ':'')+f.name;
  b.onclick=()=>playLocalIndex(i);
  box.appendChild(b);
 });
}

$('localFile').addEventListener('change',e=>{
 const files=Array.from(e.target.files||[]);
 if(!files.length)return;
 localQueue=files;
 playLocalIndex(0);
});

$('phonePlayer').addEventListener('ended',()=>{
 if(localIdx>=0 && localIdx+1<localQueue.length){
  playLocalIndex(localIdx+1);
 }
});

function setVol(v){$('volVal').textContent=v+'%';clearTimeout(volTimer);volTimer=setTimeout(()=>fetch('/vol?v='+v),150);}

$('uploadForm').addEventListener('submit',async e=>{
 e.preventDefault();const input=$('fileInput'),file=input.files[0];if(!file)return;
 if(file.size>freeBytes){$('uploadStatus').textContent='Archivo demasiado grande para el espacio disponible.';return;}
 $('uploadStatus').textContent='SUBIENDO…';
 const fd=new FormData();fd.append('file',file);
 try{
  const res=await fetch('/upload',{method:'POST',body:fd});
  if(!res.ok)throw Error(await res.text());
  $('uploadStatus').textContent='✓ ARCHIVO GUARDADO';input.value='';await loadFiles();
 }catch(err){$('uploadStatus').textContent='ERROR: '+err.message;}
});

loadFiles();setInterval(loadFiles,5000);
</script>
</body>
</html>
)rawliteral";

// ===== FUNCIONES AUXILIARES =====
String normalizePath(String name) {
  name.replace("\"", "");
  name.replace("\\", "");
  if (!name.startsWith("/")) name = "/" + name;
  return name;
}

String stripSlash(String path) {
  return path.startsWith("/") ? path.substring(1) : path;
}

bool isAudioFile(const String& name) {
  String lower = name;
  lower.toLowerCase();
  return lower.endsWith(".mp3") || lower.endsWith(".wav");
}

float targetGain() {
  return (volumePercent / 100.0f) * 1.2f;
}

void applyVolumeImmediate() {
  fadingIn = false;
  if (out) out->SetGain(targetGain());
}

void stopAudio() {
  fadingIn = false;
  if (mp3) {
    if (mp3->isRunning()) mp3->stop();
    delete mp3;
    mp3 = nullptr;
  }
  if (wav) {
    if (wav->isRunning()) wav->stop();
    delete wav;
    wav = nullptr;
  }
  if (audioFile) {
    delete audioFile;
    audioFile = nullptr;
  }
  isPlaying = false;
}

bool playFile(String path, bool useFadeIn = false) {
  path = normalizePath(path);
  if (!LittleFS.exists(path) || !isAudioFile(path)) return false;

  stopAudio();

  audioFile = new AudioFileSourceLittleFS(path.c_str());

  if (useFadeIn) {
    fadingIn = true;
    fadeStartMillis = millis();
    lastFadeStep = 0;
    out->SetGain(0.0f);
  } else {
    applyVolumeImmediate();
  }

  String lower = path;
  lower.toLowerCase();

  if (lower.endsWith(".mp3")) {
    mp3 = new AudioGeneratorMP3();
    isPlaying = mp3->begin(audioFile, out);
  } else if (lower.endsWith(".wav")) {
    wav = new AudioGeneratorWAV();
    isPlaying = wav->begin(audioFile, out);
  }

  if (isPlaying) {
    currentTrack = path;
    Serial.println("Reproduciendo: " + currentTrack);
  } else {
    Serial.println("Error al abrir audio: " + path);
    stopAudio();
  }
  return isPlaying;
}

String findFirstAudioFile() {
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) return "";
  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String n = normalizePath(String(f.name()));
      if (isAudioFile(n)) return n;
    }
    f = root.openNextFile();
  }
  return "";
}

void saveMainTrack(String path) {
  mainTrack = normalizePath(path);
  prefs.begin("audiocfg", false);
  prefs.putString("main", mainTrack);
  prefs.end();
}

void ensureMainTrackValid() {
  if (mainTrack != "" && LittleFS.exists(mainTrack)) return;
  String first = findFirstAudioFile();
  if (first != "") {
    saveMainTrack(first);
  } else {
    mainTrack = "";
  }
}

void playNextTrack() {
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) return;

  String firstAudio = "";
  String nextAudio = "";
  bool foundCurrent = false;

  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String n = normalizePath(String(f.name()));
      if (isAudioFile(n)) {
        if (firstAudio == "") firstAudio = n;
        if (foundCurrent && nextAudio == "") {
          nextAudio = n;
          break;
        }
        if (n == currentTrack) foundCurrent = true;
      }
    }
    f = root.openNextFile();
  }

  String target = (nextAudio != "") ? nextAudio : firstAudio;
  if (target != "") playFile(target, false);
}

// ===== RUTAS HTTP =====
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleList() {
  ensureMainTrackValid();

  String json = "{";
  json += "\"used\":" + String(LittleFS.usedBytes()) + ",";
  json += "\"total\":" + String(LittleFS.totalBytes()) + ",";
  json += "\"playing\":" + String(isPlaying ? "true" : "false") + ",";
  json += "\"radio\":" + String(radioMode ? "true" : "false") + ",";
  json += "\"vol\":" + String(volumePercent) + ",";
  json += "\"main\":\"" + stripSlash(mainTrack) + "\",";
  json += "\"current\":\"" + stripSlash(currentTrack) + "\",";
  json += "\"files\":[";

  File root = LittleFS.open("/");
  File f = root.openNextFile();
  bool first = true;
  while (f) {
    if (!f.isDirectory()) {
      String name = stripSlash(String(f.name()));
      if (isAudioFile(name)) {
        if (!first) json += ",";
        json += "{\"name\":\"" + name + "\",\"size\":" + String(f.size()) + "}";
        first = false;
      }
    }
    f = root.openNextFile();
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handlePlay() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Falta file");
    return;
  }
  bool ok = playFile(server.arg("file"), false);
  server.send(ok ? 200 : 404, "text/plain", ok ? "OK" : "Error");
}

void handleSetMain() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Falta file");
    return;
  }
  String path = normalizePath(server.arg("file"));
  if (!LittleFS.exists(path)) {
    server.send(404, "text/plain", "No existe");
    return;
  }
  saveMainTrack(path);
  server.send(200, "text/plain", "OK");
}

void handleStop() {
  stopAudio();
  server.send(200, "text/plain", "OK");
}

void handleRadioToggle() {
  radioMode = !radioMode;
  prefs.begin("audiocfg", false);
  prefs.putBool("radio", radioMode);
  prefs.end();
  server.send(200, "text/plain", radioMode ? "ON" : "OFF");
}

void handleVol() {
  if (server.hasArg("v")) {
    volumePercent = constrain(server.arg("v").toInt(), 0, 100);
    applyVolumeImmediate();
    prefs.begin("audiocfg", false);
    prefs.putInt("vol", volumePercent);
    prefs.end();
  }
  server.send(200, "text/plain", String(volumePercent));
}

void handleDelete() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Falta file");
    return;
  }
  String path = normalizePath(server.arg("file"));
  if (path == mainTrack) {
    server.send(403, "text/plain", "Este es el audio Principal fijo. Asigna otro como Principal antes de borrarlo.");
    return;
  }
  if (currentTrack == path) {
    stopAudio();
    currentTrack = "";
  }
  if (LittleFS.exists(path)) LittleFS.remove(path);
  server.send(200, "text/plain", "OK");
}

void handleServeFile() {
  if (!server.hasArg("name")) {
    server.send(400, "text/plain", "Falta name");
    return;
  }
  String path = normalizePath(server.arg("name"));
  if (!LittleFS.exists(path)) {
    server.send(404, "text/plain", "No encontrado");
    return;
  }
  File f = LittleFS.open(path, "r");
  String lower = path;
  lower.toLowerCase();
  String mime = lower.endsWith(".wav") ? "audio/wav" : "audio/mpeg";
  server.streamFile(f, mime);
  f.close();
}

void handleUploadDone() {
  if (uploadError) {
    server.send(507, "text/plain", "Memoria llena o error al escribir.");
  } else {
    ensureMainTrackValid();
    server.send(200, "text/plain", "OK");
  }
}

void handleUploadData() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    uploadError = false;
    stopAudio();
    String filename = normalizePath(upload.filename);
    if (LittleFS.exists(filename)) LittleFS.remove(filename);
    uploadFile = LittleFS.open(filename, "w");
    if (!uploadFile) uploadError = true;
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile && !uploadError) {
      size_t written = uploadFile.write(upload.buf, upload.currentSize);
      if (written != upload.currentSize) {
        uploadError = true;
        uploadFile.close();
        LittleFS.remove(normalizePath(upload.filename));
      }
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) uploadFile.close();
  }
}

// ===== SETUP Y LOOP =====
void setup() {
  Serial.begin(115200);
  delay(300);

  if (!LittleFS.begin(true)) {
    Serial.println("Error montando LittleFS");
  }

  prefs.begin("audiocfg", true);
  mainTrack     = prefs.getString("main", "");
  volumePercent = prefs.getInt("vol", 60);
  radioMode     = prefs.getBool("radio", false);
  prefs.end();

  ensureMainTrackValid();

  out = new AudioOutputI2S();
  out->SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  out->SetGain(0.0f);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
  WiFi.softAP(AP_SSID, AP_PASS, 1, 0, 4);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("Wi-Fi activo: ");
  Serial.println(AP_SSID);
  Serial.print("IP fija: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/list", HTTP_GET, handleList);
  server.on("/play", HTTP_GET, handlePlay);
  server.on("/setmain", HTTP_GET, handleSetMain);
  server.on("/stop", HTTP_GET, handleStop);
  server.on("/radio", HTTP_GET, handleRadioToggle);
  server.on("/vol", HTTP_GET, handleVol);
  server.on("/delete", HTTP_DELETE, handleDelete);
  server.on("/file", HTTP_GET, handleServeFile);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUploadData);
  server.begin();

  bootMillis = millis();
}

void loop() {
  server.handleClient();

  if (!bootAutoPlayDone && (millis() - bootMillis >= BOOT_DELAY_MS)) {
    bootAutoPlayDone = true;
    ensureMainTrackValid();
    if (mainTrack != "") {
      playFile(mainTrack, true);
    }
  }

  if (isPlaying && fadingIn) {
    unsigned long now = millis();
    if (now - lastFadeStep >= 60) {
      lastFadeStep = now;
      unsigned long elapsed = now - fadeStartMillis;
      if (elapsed >= FADE_IN_MS) {
        out->SetGain(targetGain());
        fadingIn = false;
      } else {
        float ratio = (float)elapsed / (float)FADE_IN_MS;
        out->SetGain(targetGain() * ratio);
      }
    }
  }

  if (isPlaying) {
    bool stillRunning = false;
    if (mp3 && mp3->isRunning()) {
      stillRunning = mp3->loop();
    } else if (wav && wav->isRunning()) {
      stillRunning = wav->loop();
    }

    if (!stillRunning) {
      stopAudio();
      if (radioMode) {
        playNextTrack();
      }
    }
  }
}
