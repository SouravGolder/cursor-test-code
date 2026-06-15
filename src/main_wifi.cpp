// ===========================================================================
//  ESP32 4-wheel drift car  -  Wi-Fi control firmware
// ===========================================================================
//
//  The ESP32 hosts its own Wi-Fi network (Access Point) and a small web page.
//  Connect your phone/laptop to the network below, open the shown IP address
//  in a browser, and drive the car with on-screen buttons.
//
//      Network (SSID): ESP32-Car
//      Password:       12345678
//      URL:            http://192.168.4.1
//
//  Prefer to join your home router instead of hosting an AP? Set USE_AP to 0
//  and fill in STA_SSID / STA_PASS below; the IP is printed to Serial @115200.
//
//  Controls are "hold to move, release to stop" so the car never runs away.
// ---------------------------------------------------------------------------

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

#include "car.h"
#include "config.h"

// ---- Network mode ---------------------------------------------------------
#define USE_AP 1  // 1 = ESP32 creates its own hotspot, 0 = join an existing one

// Access-Point credentials (used when USE_AP == 1).
static const char *AP_SSID = "ESP32-Car";
static const char *AP_PASS = "12345678";  // must be >= 8 chars, or "" for open

// Station credentials (used when USE_AP == 0).
static const char *STA_SSID = "YOUR_WIFI_SSID";
static const char *STA_PASS = "YOUR_WIFI_PASSWORD";

static WebServer server(80);

// ---- Web UI ---------------------------------------------------------------
static const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>ESP32 Drift Car</title>
<style>
  :root { --bg:#0f172a; --card:#1e293b; --accent:#38bdf8; --txt:#e2e8f0; }
  * { box-sizing:border-box; -webkit-tap-highlight-color:transparent; }
  body { margin:0; font-family:system-ui,Segoe UI,Roboto,sans-serif;
         background:var(--bg); color:var(--txt); text-align:center;
         user-select:none; padding:18px; }
  h1 { font-size:1.25rem; margin:.2rem 0 1rem; }
  .pad { display:grid; grid-template-columns:repeat(3,90px);
         grid-template-rows:repeat(3,90px); gap:12px; justify-content:center; }
  button { font-size:1.8rem; border:none; border-radius:18px; color:#0f172a;
           background:var(--accent); box-shadow:0 4px 0 #0284c7;
           transition:transform .05s, box-shadow .05s; }
  button:active { transform:translateY(4px); box-shadow:0 0 0 #0284c7; }
  .stop { background:#f43f5e; box-shadow:0 4px 0 #be123c; color:#fff; }
  .empty { visibility:hidden; }
  .speed { margin-top:22px; }
  input[type=range] { width:240px; }
  .status { margin-top:14px; min-height:1.2em; color:var(--accent); font-size:.95rem; }
</style>
</head>
<body>
  <h1>ESP32 4-Wheel Drift Car</h1>
  <div class="pad">
    <div class="empty"></div>
    <button data-cmd="forward">&#9650;</button>
    <div class="empty"></div>
    <button data-cmd="left">&#9664;</button>
    <button class="stop" data-cmd="stop">&#9632;</button>
    <button data-cmd="right">&#9654;</button>
    <div class="empty"></div>
    <button data-cmd="backward">&#9660;</button>
    <div class="empty"></div>
  </div>
  <div class="speed">
    Speed: <span id="spv">200</span>
    <br><input id="sp" type="range" min="0" max="255" value="200">
  </div>
  <div class="status" id="st">ready</div>
<script>
  const st = document.getElementById('st');
  function send(cmd, extra='') {
    fetch('/cmd?move=' + cmd + extra).then(r => r.text())
      .then(t => st.textContent = t)
      .catch(() => st.textContent = 'connection lost');
  }
  // Hold a direction button to move, release/leave to stop.
  document.querySelectorAll('button[data-cmd]').forEach(b => {
    const cmd = b.dataset.cmd;
    if (cmd === 'stop') {
      b.addEventListener('click', () => send('stop'));
      return;
    }
    const start = e => { e.preventDefault(); send(cmd); };
    const end   = e => { e.preventDefault(); send('stop'); };
    b.addEventListener('touchstart', start, {passive:false});
    b.addEventListener('touchend',   end,   {passive:false});
    b.addEventListener('touchcancel',end,   {passive:false});
    b.addEventListener('mousedown',  start);
    b.addEventListener('mouseup',    end);
    b.addEventListener('mouseleave', end);
  });
  // Speed slider.
  const sp = document.getElementById('sp'), spv = document.getElementById('spv');
  sp.addEventListener('input', () => {
    spv.textContent = sp.value;
    send('speed', '&value=' + sp.value);
  });
</script>
</body>
</html>
)HTML";

// ---- HTTP handlers --------------------------------------------------------
static void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

static void handleCmd() {
  String move = server.arg("move");
  String reply = move;

  if (move == "forward") {
    carDrive(Drive::Forward);
  } else if (move == "backward") {
    carDrive(Drive::Backward);
  } else if (move == "left") {
    carDrive(Drive::SpinLeft);
  } else if (move == "right") {
    carDrive(Drive::SpinRight);
  } else if (move == "stop") {
    carDrive(Drive::Stop);
  } else if (move == "speed") {
    int v = server.arg("value").toInt();
    v = constrain(v, 0, 255);
    carSetSpeed((uint8_t)v);
    reply = "speed=" + String(v);
  } else {
    server.send(400, "text/plain", "unknown command");
    return;
  }
  server.send(200, "text/plain", reply);
}

static void handleNotFound() {
  server.send(404, "text/plain", "not found");
}

// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);

  carBegin();

  // Blink the onboard LED on boot so you can confirm the firmware actually
  // uploaded and is running (same idea as the standalone LED test sketch).
  ledBlink(3);

#if USE_AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress ip = WiFi.softAPIP();
  Serial.printf("\nAccess Point started.\n  SSID: %s\n  PASS: %s\n  URL : http://%s\n",
                AP_SSID, AP_PASS, ip.toString().c_str());
#else
  WiFi.mode(WIFI_STA);
  WiFi.begin(STA_SSID, STA_PASS);
  Serial.printf("\nConnecting to %s", STA_SSID);
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print('.');
  }
  Serial.printf("\nConnected. Open http://%s\n", WiFi.localIP().toString().c_str());
#endif

  server.on("/", handleRoot);
  server.on("/cmd", handleCmd);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started.");

  // Steady LED = ready to drive.
  digitalWrite(PIN_STATUS_LED, HIGH);
}

void loop() {
  server.handleClient();
}
