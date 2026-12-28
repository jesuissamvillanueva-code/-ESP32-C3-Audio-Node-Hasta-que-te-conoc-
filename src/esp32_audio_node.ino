#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include "AudioFileSourceLittleFS.h"
#include "AudioGeneratorMP3.h"
#include "AudioGeneratorWAV.h"
#include "AudioOutputI2S.h"

// ===== WI-FI LOCAL (IP FIJA 192.168.4.1) =====
const char* AP_SSID = "Love & Other Drugs";
const char* AP_PASS = "genesis1";

IPAddress AP_IP(192, 168, 4, 1);
IPAddress AP_GATEWAY(192, 168, 4, 1);
IPAddress AP_SUBNET(255, 255, 255, 0);

// ===== PINES I2S (ESP32-C3 SuperMini -> MAX98357A) =====
#define I2S_BCLK 5
#define I2S_LRC  6
#define I2S_DOUT 7
#define PIN_SD   -1   // Cambia a GPIO si controlas SD; -1 si va a 3.3V/flotante

// ===== BLE (enlace de acceso a la pagina web) =====
#define SERVICE_UUID  "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_URL_UUID "827e6540-26a1-43b9-9f76-8f9e4c1a2b3c"

// Archivo objetivo si existe; si no, toma el primer audio en LittleFS
const char* TARGET_AUDIO = "/JeSuisSam.mp3";

const unsigned long BOOT_DELAY_MS = 2500;
const unsigned long FADE_IN_MS    = 3500;

WebServer server(80);
Preferences prefs;

AudioFileSourceLittleFS *audioFile = nullptr;
AudioGeneratorMP3 *mp3 = nullptr;
AudioGeneratorWAV *wav = nullptr;
AudioOutputI2S *out = nullptr;

File uploadFile;
bool uploadError = false;
String lastUploadedName = "";

String mainTrack = "";
String currentTrack = "";
bool isPlaying = false;
bool radioMode = true;
int volumePercent = 75;

unsigned long bootMillis = 0;
bool bootAutoPlayDone = false;
bool fadingIn = false;
unsigned long fadeStartMillis = 0;
unsigned long lastFadeStep = 0;
unsigned long lastDiagMillis = 0;

// ===== INTERFAZ HTML5 EMBEBIDA (SIN RAW STRING) =====
const char INDEX_HTML[] PROGMEM =
"<!DOCTYPE html><html lang='es'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>Hasta que te conocí | ESP32 Audio Node</title><style>"
":root{--bg:#08090d;--panel:#12151d;--line:#292b35;--red:#ff304f;--white:#f1f2f6;--muted:#9295a1;--green:#4cdb91}"
"*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--white);font-family:system-ui,sans-serif;padding:18px}"
".shell{max-width:680px;margin:auto}.panel{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:16px;margin-bottom:14px}"
".head{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}.mini{font:11px ui-monospace,monospace;color:var(--muted)}"
"button{background:#1a1f2b;color:#fff;border:1px solid #393b46;border-radius:6px;padding:8px 12px;cursor:pointer;margin-right:6px}"
"button.red{background:#b90f31;border-color:#ff304f}.row{display:flex;justify-content:space-between;align-items:center;border-top:1px solid #252832;padding:9px 0}"
".bar{height:5px;background:#282b34;border-radius:4px;overflow:hidden;margin:8px 0}.fill{height:100%;width:0;background:var(--red)}"
"</style></head><body><div class='shell'>"
"<div class='panel'><div class='head'><strong>ESP32-C3 // AUDIO NODE</strong><span class='mini' id='conn'>192.168.4.1</span></div>"
"<div id='now' style='font-size:18px;font-weight:700'>Sin reproducción</div><div class='mini' id='meta' style='margin:4px 0 12px'>Salida directa MAX98357A</div>"
"<button class='red' onclick='stopP()'>Detener</button><button onclick='nextP()'>Siguiente</button><button id='rb' onclick='toggleR()'>Bucle: OFF</button>"
"<div style='margin-top:12px' class='mini'>Volumen: <span id='vv'>75</span>%</div><input id='vol' type='range' min='0' max='100' value='75' style='width:100%' oninput='setV(this.value)'></div>"
"<div class='panel'><div class='head'><strong>Biblioteca LittleFS</strong><button onclick='loadF()'>↻ Actualizar</button></div>"
"<div class='mini' id='mem'>Leyendo…</div><div class='bar'><div class='fill' id='fill'></div></div><div id='list'></div></div>"
"<div class='panel'><div class='head'><strong>Subir audio</strong><span class='mini'>MP3 · WAV</span></div>"
"<form id='uf'><input id='fi' type='file' accept='.mp3,.wav,audio/mpeg,audio/wav' required><button type='submit'>Subir y sonar</button></form>"
"<div class='mini' id='toast' style='margin-top:8px;color:var(--green)'></div></div>"
"</div><script>"
"let volTimer;const $=id=>document.getElementById(id);"
"async function loadF(){try{const r=await fetch('/list');if(!r.ok)throw 0;const d=await r.json();"
"$('conn').textContent='CONECTADO';$('now').textContent=d.playing?d.current:'Sin reproducción';"
"$('meta').textContent=d.playing?'SONANDO EN PARLANTE':'STANDBY';"
"$('rb').textContent='Bucle: '+(d.radio?'ON':'OFF');$('vol').value=d.vol;$('vv').textContent=d.vol;"
"const free=Math.max(0,d.total-d.used);$('mem').textContent=`Usado ${(d.used/1024).toFixed(0)} KB / ${(d.total/1024).toFixed(0)} KB · Libre ${(free/1024).toFixed(0)} KB`;"
"$('fill').style.width=(d.total?Math.min(100,d.used/d.total*100):0)+'%';"
"const l=$('list');l.innerHTML='';"
"if(!d.files.length){l.innerHTML='<div class=mini>Sin archivos en LittleFS.</div>';return;}"
"d.files.forEach(f=>{const row=document.createElement('div');row.className='row';"
"const m=f.name===d.main;row.innerHTML=`<div><div>${f.name}${m?' ★':''}</div><div class=mini>${(f.size/1024).toFixed(1)} KB</div></div>`;"
"const act=document.createElement('div');"
"const bp=document.createElement('button');bp.textContent='▶';bp.onclick=()=>fetch('/play?file='+encodeURIComponent(f.name)).then(loadF);"
"const bs=document.createElement('button');bs.textContent='★';bs.disabled=m;bs.onclick=()=>fetch('/setmain?file='+encodeURIComponent(f.name)).then(loadF);"
"const bd=document.createElement('button');bd.textContent='✕';bd.disabled=m;bd.onclick=()=>fetch('/delete?file='+encodeURIComponent(f.name),{method:'DELETE'}).then(loadF);"
"act.append(bp,bs,bd);row.append(act);l.append(row);});}catch(e){$('conn').textContent='SIN CONEXIÓN';}}"
"function stopP(){fetch('/stop').then(loadF);}function nextP(){fetch('/next').then(loadF);}function toggleR(){fetch('/radio').then(loadF);}"
"function setV(v){$('vv').textContent=v;clearTimeout(volTimer);volTimer=setTimeout(()=>fetch('/vol?v='+v),150);}"
"$('uf').onsubmit=async e=>{e.preventDefault();const f=$('fi').files[0];if(!f)return;$('toast').textContent='Subiendo…';"
"const fd=new FormData();fd.append('file',f);const r=await fetch('/upload',{method:'POST',body:fd});"
"$('toast').textContent=r.ok?'✓ Guardado y reproduciendo':'Error al subir';$('fi').value='';loadF();};"
"loadF();setInterval(loadF,4000);"
"</script></body></html>";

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
  String l = name;
  l.toLowerCase();
  return l.endsWith(".mp3") || l.endsWith(".wav");
}

float targetGain() {
  return (volumePercent / 100.0f) * 1.4f;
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
    audioFile->close();
    delete audioFile;
    audioFile = nullptr;
  }
  isPlaying = false;
  Serial.println("[AUDIO] Detenido.");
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
  if (LittleFS.exists(TARGET_AUDIO)) {
    saveMainTrack(TARGET_AUDIO);
    return;
  }
  String first = findFirstAudioFile();
  if (first != "") saveMainTrack(first);
  else mainTrack = "";
}

bool playFile(String path, bool useFadeIn = false) {
  path = normalizePath(path);
  if (!LittleFS.exists(path) || !isAudioFile(path)) {
    Serial.printf("[AUDIO] Archivo no encontrado: %s\n", path.c_str());
    return false;
  }

  stopAudio();

  audioFile = new AudioFileSourceLittleFS(path.c_str());
  if (!audioFile) {
    Serial.println("[AUDIO] Fallo al abrir AudioFileSourceLittleFS");
    return false;
  }

  out->SetGain(useFadeIn ? 0.04f : targetGain());

  String l = path;
  l.toLowerCase();
  bool ok = false;
  if (l.endsWith(".mp3")) {
    mp3 = new AudioGeneratorMP3();
    ok = mp3->begin(audioFile, out);
  } else if (l.endsWith(".wav")) {
    wav = new AudioGeneratorWAV();
    ok = wav->begin(audioFile, out);
  }

  if (!ok) {
    Serial.printf("[AUDIO] decoder begin() fallo en %s\n", path.c_str());
    stopAudio();
    return false;
  }

  currentTrack = path;
  isPlaying = true;
  if (useFadeIn) {
    fadingIn = true;
    fadeStartMillis = millis();
    lastFadeStep = 0;
  }
  Serial.printf("[AUDIO] Reproduciendo %s (heap=%u)\n", currentTrack.c_str(), ESP.getFreeHeap());
  return true;
}

void playNextTrack() {
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) return;
  String firstAudio = "", nextAudio = "";
  bool foundCurrent = false;
  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String n = normalizePath(String(f.name()));
      if (isAudioFile(n)) {
        if (firstAudio == "") firstAudio = n;
        if (foundCurrent && nextAudio == "") { nextAudio = n; break; }
        if (n == currentTrack) foundCurrent = true;
      }
    }
    f = root.openNextFile();
  }
  String target = (nextAudio != "") ? nextAudio : firstAudio;
  if (target != "") playFile(target, false);
}

void initBLE() {
  BLEDevice::init("ESP32-Audio-Node");
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);
  BLECharacteristic *pUrlChar = pService->createCharacteristic(
    CHAR_URL_UUID,
    BLECharacteristic::PROPERTY_READ
  );
  pUrlChar->setValue("http://192.168.4.1");
  pService->start();
  BLEAdvertising *pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(SERVICE_UUID);
  pAdv->setScanResponse(true);
  pAdv->start();
  Serial.println("[BLE] Anunciando http://192.168.4.1");
}

void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

void handleList() {
  ensureMainTrackValid();
  String json = "{\"used\":" + String(LittleFS.usedBytes()) +
                ",\"total\":" + String(LittleFS.totalBytes()) +
                ",\"playing\":" + String(isPlaying ? "true" : "false") +
                ",\"radio\":" + String(radioMode ? "true" : "false") +
                ",\"vol\":" + String(volumePercent) +
                ",\"main\":\"" + stripSlash(mainTrack) +
                "\",\"current\":\"" + stripSlash(currentTrack) + "\",\"files\":[";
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
  if (!server.hasArg("file")) { server.send(400, "text/plain", "Falta file"); return; }
  server.send(playFile(server.arg("file"), false) ? 200 : 404, "text/plain", "OK");
}
void handleNext() { playNextTrack(); server.send(200, "text/plain", "OK"); }
void handleSetMain() {
  if (!server.hasArg("file")) { server.send(400, "text/plain", "Falta file"); return; }
  String p = normalizePath(server.arg("file"));
  if (!LittleFS.exists(p)) { server.send(404, "text/plain", "No existe"); return; }
  saveMainTrack(p);
  server.send(200, "text/plain", "OK");
}
void handleStop() { stopAudio(); server.send(200, "text/plain", "OK"); }
void handleRadioToggle() {
  radioMode = !radioMode;
  prefs.begin("audiocfg", false); prefs.putBool("radio", radioMode); prefs.end();
  server.send(200, "text/plain", radioMode ? "ON" : "OFF");
}
void handleVol() {
  if (server.hasArg("v")) {
    volumePercent = constrain(server.arg("v").toInt(), 0, 100);
    applyVolumeImmediate();
    prefs.begin("audiocfg", false); prefs.putInt("vol", volumePercent); prefs.end();
  }
  server.send(200, "text/plain", String(volumePercent));
}
void handleDelete() {
  if (!server.hasArg("file")) { server.send(400, "text/plain", "Falta file"); return; }
  String p = normalizePath(server.arg("file"));
  if (p == mainTrack) { server.send(403, "text/plain", "Principal protegido"); return; }
  if (currentTrack == p) { stopAudio(); currentTrack = ""; }
  if (LittleFS.exists(p)) LittleFS.remove(p);
  server.send(200, "text/plain", "OK");
}
void handleUploadDone() {
  if (uploadError) {
    server.send(507, "text/plain", "Sin espacio");
  } else {
    ensureMainTrackValid();
    if (lastUploadedName != "") playFile(lastUploadedName, false);
    server.send(200, "text/plain", "OK");
  }
}
void handleUploadData() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    uploadError = false;
    stopAudio();
    String fn = normalizePath(u.filename);
    lastUploadedName = fn;
    if (LittleFS.exists(fn)) LittleFS.remove(fn);
    uploadFile = LittleFS.open(fn, "w");
    if (!uploadFile) uploadError = true;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (uploadFile && !uploadError && uploadFile.write(u.buf, u.currentSize) != u.currentSize) {
      uploadError = true;
      uploadFile.close();
      LittleFS.remove(normalizePath(u.filename));
    }
  } else if (u.status == UPLOAD_FILE_END) {
    if (uploadFile) uploadFile.close();
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n=== ESP32-C3 AUDIO NODE ===");

  if (PIN_SD >= 0) {
    pinMode(PIN_SD, OUTPUT);
    digitalWrite(PIN_SD, HIGH);
  }

  if (!LittleFS.begin(true)) {
    Serial.println("[FS] Error montando LittleFS");
  } else {
    Serial.printf("[FS] LittleFS %u / %u bytes\n",
                  (unsigned)LittleFS.usedBytes(), (unsigned)LittleFS.totalBytes());
  }

  prefs.begin("audiocfg", true);
  mainTrack = prefs.getString("main", "");
  volumePercent = prefs.getInt("vol", 75);
  radioMode = prefs.getBool("radio", true);
  prefs.end();
  ensureMainTrackValid();

  out = new AudioOutputI2S();
  out->SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  out->SetChannels(1);
  out->SetGain(0.0f);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
  bool apOk = WiFi.softAP(AP_SSID, AP_PASS, 1, 0, 4);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  Serial.printf("[WIFI] AP='%s' ok=%d IP=%s\n",
                AP_SSID, apOk, WiFi.softAPIP().toString().c_str());

  initBLE();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/list", HTTP_GET, handleList);
  server.on("/play", HTTP_GET, handlePlay);
  server.on("/next", HTTP_GET, handleNext);
  server.on("/setmain", HTTP_GET, handleSetMain);
  server.on("/stop", HTTP_GET, handleStop);
  server.on("/radio", HTTP_GET, handleRadioToggle);
  server.on("/vol", HTTP_GET, handleVol);
  server.on("/delete", HTTP_DELETE, handleDelete);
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
    } else {
      Serial.println("[BOOT] Sin audio en LittleFS. Sube data/JeSuisSam.mp3 o usa 192.168.4.1.");
    }
  }

  if (isPlaying && fadingIn) {
    unsigned long now = millis();
    if (now - lastFadeStep >= 60) {
      lastFadeStep = now;
      unsigned long el = now - fadeStartMillis;
      if (el >= FADE_IN_MS) {
        out->SetGain(targetGain());
        fadingIn = false;
      } else {
        out->SetGain(targetGain() * ((float)el / (float)FADE_IN_MS));
      }
    }
  }

  if (isPlaying) {
    bool run = false;
    if (mp3 && mp3->isRunning()) run = mp3->loop();
    else if (wav && wav->isRunning()) run = wav->loop();

    if (!run) {
      stopAudio();
      if (radioMode) playNextTrack();
    }
  }

  if (millis() - lastDiagMillis > 5000) {
    lastDiagMillis = millis();
    Serial.printf("[DBG] playing=%d track=%s heap=%u\n",
                  isPlaying, currentTrack.c_str(), ESP.getFreeHeap());
  }
}
