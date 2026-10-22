// Mobil RC ESP32 + L298N, dikontrol joystick web lewat WiFi Access Point.
// Sambung HP ke WiFi "RC-Car-ESP32" (pass 12345678), lalu buka http://192.168.4.1

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// Pin L298N
const int ENA = 25, IN1 = 16, IN2 = 17;  // motor kiri  (OUT1/OUT2)
const int ENB = 26, IN3 = 18, IN4 = 19;  // motor kanan (OUT3/OUT4)

const char *SSID = "RC-Car-ESP32";
const char *PASS = "12345678";

const int MIN_DUTY = 90;              // duty minimum agar motor mulai berputar
const unsigned long FAILSAFE_MS = 500; // berhenti jika tidak ada perintah

WebServer server(80);
DNSServer dns;
unsigned long lastCmd = 0;

const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>RC Car</title>
<style>
html,body{margin:0;height:100%;background:#111;color:#eee;font-family:sans-serif;
  touch-action:none;user-select:none;-webkit-user-select:none;overflow:hidden}
body{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:20px}
#base{width:260px;height:260px;border-radius:50%;background:#222;border:3px solid #444;position:relative}
#knob{width:100px;height:100px;border-radius:50%;background:#e33;position:absolute;
  left:80px;top:80px;box-shadow:0 0 20px #e336}
#info{font-size:14px;color:#999}
</style></head><body>
<h2 style="margin:0">RC Car</h2>
<div id="base"><div id="knob"></div></div>
<div id="info">x: 0 &nbsp; y: 0</div>
<script>
const base=document.getElementById('base'),knob=document.getElementById('knob'),info=document.getElementById('info');
const R=130,KR=50,MAX=R-KR;
let x=0,y=0,sx=null,sy=null,busy=false,last=0,active=null;
function setKnob(dx,dy){knob.style.left=(80+dx)+'px';knob.style.top=(80+dy)+'px';}
function move(e){
  const r=base.getBoundingClientRect();
  let dx=e.clientX-(r.left+R),dy=e.clientY-(r.top+R);
  const d=Math.hypot(dx,dy);if(d>MAX){dx*=MAX/d;dy*=MAX/d;}
  setKnob(dx,dy);
  x=Math.round(dx/MAX*100);y=Math.round(-dy/MAX*100);
}
base.addEventListener('pointerdown',e=>{active=e.pointerId;base.setPointerCapture(e.pointerId);move(e);});
base.addEventListener('pointermove',e=>{if(e.pointerId===active)move(e);});
function release(e){if(e.pointerId!==active)return;active=null;x=0;y=0;setKnob(0,0);send(true);}
base.addEventListener('pointerup',release);
base.addEventListener('pointercancel',release);
function send(force){
  if(busy&&!force)return;
  const now=Date.now();
  if(!force&&x===sx&&y===sy&&now-last<200)return; // keepalive tiap 200ms
  busy=true;sx=x;sy=y;last=now;
  info.innerHTML='x: '+x+' &nbsp; y: '+y;
  fetch('/c?x='+x+'&y='+y).catch(()=>{}).finally(()=>busy=false);
}
setInterval(send,50);
</script></body></html>)HTML";

// v: -255..255
void driveMotor(int en, int inA, int inB, int v) {
  digitalWrite(inA, v > 0);
  digitalWrite(inB, v < 0);
  ledcWrite(en, abs(v));
}

// x, y: -100..100 -> differential drive
void drive(int x, int y) {
  int l = constrain(y + x, -100, 100);
  int r = constrain(y - x, -100, 100);
  auto toDuty = [](int v) {
    if (abs(v) < 5) return 0;
    int d = map(abs(v), 5, 100, MIN_DUTY, 255);
    return v > 0 ? d : -d;
  };
  driveMotor(ENA, IN1, IN2, toDuty(l));
  driveMotor(ENB, IN3, IN4, toDuty(r));
}

void handleCmd() {
  drive(server.arg("x").toInt(), server.arg("y").toInt());
  lastCmd = millis();
  server.send(204);
}

void setup() {
  Serial.begin(115200);
  for (int p : {IN1, IN2, IN3, IN4}) pinMode(p, OUTPUT);
  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);
  drive(0, 0);

  WiFi.softAP(SSID, PASS);
  dns.start(53, "*", WiFi.softAPIP());  // captive portal: halaman muncul otomatis

  server.on("/", [] { server.send_P(200, "text/html", PAGE); });
  server.on("/c", handleCmd);
  server.onNotFound([] {
    server.sendHeader("Location", "http://192.168.4.1/");
    server.send(302);
  });
  server.begin();
  Serial.printf("AP %s siap, buka http://%s\n", SSID, WiFi.softAPIP().toString().c_str());
}

void loop() {
  dns.processNextRequest();
  server.handleClient();
  if (lastCmd && millis() - lastCmd > FAILSAFE_MS) {
    drive(0, 0);
    lastCmd = 0;
  }
}
