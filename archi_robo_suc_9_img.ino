#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <DNSServer.h>
#include <FluxGarage_RoboEyes.h>

const byte DNS_PORT = 53;
DNSServer dnsServer;

// --- PIN DEFINITIONS FOR ESP32 DEVKIT V1 ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 21       // PHYSICALLY CONNECT TO PIN D21
#define SCL_PIN 22       // PHYSICALLY CONNECT TO PIN D22
#define TOUCH_PIN 23     // TOUCH SENSOR AT PIN D23
#define BUZZER_PIN 5
#define LED1_PIN 26      // Positive of LED 1 connected to D26
#define LED2_PIN 27      // Positive of LED 2 connected to D27
#define SWITCH_PIN 33    // Middle pin of switch connected to D33

enum SystemMode {
  MODE_DESKBUDDY_MAIN,  // Standard clock, weather, or animations
  MODE_CANVAS,          // The web-driven digital canvas mode
  MODE_TEXT_DISPLAY,    // The web-driven message display mode
  MODE_DINO_GAME,       // Chrome Dino game mode
  MODE_MEDIA            // Image / video player mode
};
SystemMode currentMode = MODE_DESKBUDDY_MAIN; 

bool screenNeedsUpdate = false;
unsigned long lastDisplayUpdate = 0;

// Instantiate display object using SSD1306 library
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
// Create a RoboEyes instance using the display driver
RoboEyes<Adafruit_SSD1306> roboEyes(display); 

// --- WEATHER ICONS ---
const unsigned char bmp_clear[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0xc0, 0x80, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x01, 0x0f, 0xf0, 0x80, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_clouds[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x00, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0xe0, 0x1c, 0x00, 0x00, 0xc0, 0x18, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x00, 0x60, 0x00, 0x02, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_sun[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x10, 0x08, 0x04, 0x20, 0x03, 0xc0, 0x27, 0xe4, 0x07, 0xe0, 0x07, 0xe0, 0x27, 0xe4, 0x03, 0xc0, 0x04, 0x20, 0x10, 0x08, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x00, 0x00, 0x44, 0x44, 0x22, 0x22, 0x11, 0x11 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x7c, 0x38, 0x00 };

// --- SYSTEM GLOBALS ---
int currentPage = 0;
bool highBrightness = true;
int tapCounter = 0;
unsigned long lastTapTime = 0;
bool lastPinState = false;
unsigned long pressStartTime = 0;
bool isLongPressHandled = false;
const unsigned long LONG_PRESS_TIME = 800;
const unsigned long DOUBLE_TAP_DELAY = 300;
unsigned long lastPageSwitch = 0;
const unsigned long PAGE_INTERVAL       =  8000;  // ms each non-expression page is shown
const unsigned long EMO_PAGE_INTERVAL   = 25000;  // ms the expression/face page is shown

// Mood Index Declarations
#define MOOD_NORMAL 0
#define MOOD_HAPPY 1
#define MOOD_SURPRISED 2
#define MOOD_SLEEPY 3
#define MOOD_ANGRY 4
#define MOOD_SAD 5
#define MOOD_EXCITED 6
#define MOOD_LOVE 7
#define MOOD_SUSPICIOUS 8
int currentMood = MOOD_NORMAL;
int currentLedMode = 4; // 1 = First ON, 2 = Second ON, 3 = Both ON, 4 = Alternating, 5 = Blink First, 6 = Blink Second, 0 = All OFF

String city, countryCode, apiKey, wifiSsid, wifiPass;
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Loading", weatherDesc = "Wait...";

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";
String tzString;

#define CONFIG_AP_SSID   "Kammo-Setup"
#define CONFIG_AP_PASS   "12345678"

Preferences prefs;
WebServer configServer(80);
bool inConfigMode = false;
String currentMessage = "Hello World!";

// (Flappy Bird game state variables removed)

// --- CHROME DINO GAME STATE ---
float dinoY         = 44.0;
float dinoVelY      = 0.0;
float cactusX       = 128.0;
float dinoSpeed     = 3.0;
int   dinoScore     = 0;
bool  dinoGameOver  = false;
bool  dinoStarted   = false;
bool  scoreCounted  = false;
unsigned long lastDinoFrame = 0;
bool  lastDinoTouchState = false;



// --- CRITICAL RAM FIX: FLASH CANVAS HTML ALIGNMENT ---
const char CANVAS_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html>
<head>
  <title>Kammo Canvas</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <style>
    body { text-align: center; font-family: Arial, sans-serif; background: #f4f4f9; padding: 20px; margin: 0; }
    canvas { border: 2px solid #222; background: #fff; touch-action: none; width: 90vw; max-width: 500px; height: auto; image-rendering: pixelated; box-shadow: 0 4px 10px rgba(0,0,0,0.15); }
    .btn { margin: 10px; padding: 12px 24px; font-size: 16px; font-weight: bold; border: none; border-radius: 5px; cursor: pointer; color: white; }
    .btn-clear { background-color: #e74c3c; }
    .btn-back { background-color: #34495e; }
  </style>
</head>
<body>
  <h2>Kammo Digital Canvas</h2>
  <canvas id="canvas" width="128" height="64"></canvas><br>
  <button class="btn btn-clear" onclick="clearDisplay()">Clear Screen</button>
  <button class="btn btn-back" onclick="goBack()">Back to Main Screen</button>
  <script>
    const canvas = document.getElementById('canvas'); const ctx = canvas.getContext('2d');
    let painting = false; let lastX = 0, lastY = 0; let coordQueue = [];
    function getPos(e) {
      const rect = canvas.getBoundingClientRect();
      const clientX = e.touches ? e.touches[0].clientX : e.clientX;
      const clientY = e.touches ? e.touches[0].clientY : e.clientY;
      return { x: Math.floor((clientX - rect.left) * (canvas.width / rect.width)), y: Math.floor((clientY - rect.top) * (canvas.height / rect.height)) }   }
    function startDrawing(e) { painting = true; const pos = getPos(e); lastX = pos.x; lastY = pos.y; addStroke(lastX, lastY, lastX, lastY); if(e.touches) e.preventDefault(); }
    function draw(e) { if (!painting) return; const pos = getPos(e); addStroke(lastX, lastY, pos.x, pos.y); lastX = pos.x; lastY = pos.y; if(e.touches) e.preventDefault(); }
    function addStroke(x1, y1, x2, y2) { ctx.beginPath(); ctx.strokeStyle = "black"; ctx.lineWidth = 1; ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke(); coordQueue.push(`${x1},${y1},${x2},${y2}`); }
    setInterval(() => { if (coordQueue.length === 0) return; const dataParam = coordQueue.join(';'); coordQueue = []; fetch(`/draw?data=${dataParam}`); }, 50);
    function clearDisplay() { ctx.clearRect(0, 0, canvas.width, canvas.height); fetch("/clear"); }
    function goBack() { fetch("/exitcanvas").then(() => { window.location.href = "/"; }); }
    canvas.addEventListener("mousedown", startDrawing); canvas.addEventListener("mousemove", draw); window.addEventListener("mouseup", () => painting = false);
    canvas.addEventListener("touchstart", startDrawing, { passive: false }); canvas.addEventListener("touchmove", draw, { passive: false }); canvas.addEventListener("touchend", () => painting = false);
  </script>
</body></html>
)rawliteral";

const char TEXT_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html>
<head>
  <title>Kammo Message Board</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <style>
    body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; text-align: center; background: #0c1929; color: #e8f4fc; padding: 20px; margin: 0; }
    .card { background: rgba(26, 45, 71, 0.75); border: 1px solid rgba(255,255,255,0.08); border-radius: 12px; padding: 24px; max-width: 400px; margin: 40px auto; box-shadow: 0 8px 32px rgba(0,0,0,0.3); backdrop-filter: blur(8px); }
    h2 { color: #3498db; margin-top: 0; font-size: 24px; font-weight: 600; letter-spacing: 0.5px; }
    p { font-size: 14px; color: #a0b2c6; margin-bottom: 20px; }
    input[type="text"] { width: 100%; padding: 12px; margin: 15px 0 5px 0; border: 1px solid #2d4a6f; border-radius: 6px; box-sizing: border-box; background: #102035; color: #e8f4fc; font-size: 16px; outline: none; transition: border 0.3s; }
    input[type="text"]:focus { border-color: #3498db; }
    .char-count { text-align: right; font-size: 12px; color: #627d98; margin-bottom: 15px; }
    .btn { display: block; width: 100%; margin-top: 10px; padding: 12px; font-size: 16px; font-weight: bold; border: none; border-radius: 6px; cursor: pointer; color: white; transition: background 0.2s, transform 0.1s; }
    .btn-send { background: #3498db; }
    .btn-send:hover { background: #2980b9; }
    .btn-send:active { transform: scale(0.98); }
    .btn-clear { background: #e74c3c; }
    .btn-clear:hover { background: #c0392b; }
    .btn-clear:active { transform: scale(0.98); }
    .btn-back { background: #34495e; }
    .btn-back:hover { background: #2c3e50; }
    .btn-back:active { transform: scale(0.98); }
  </style>
</head>
<body>
  <div class="card">
    <h2>Kammo Message Board</h2>
    <p>Type text below to update the OLED screen</p>
    <form action="/message" method="POST" id="msgForm">
      <input type="text" id="message" name="message" placeholder="Type your message here" maxlength="50" autocomplete="off">
      <div class="char-count"><span id="count">0</span>/50</div>
      <button class="btn btn-send" type="submit">Send to Display</button>
    </form>
    <button class="btn btn-clear" style="margin-top: 10px;" onclick="clearMessage()">Clear Display</button>
    <button class="btn btn-back" style="margin-top: 10px;" onclick="goBack()">Back to Main Screen</button>
  </div>
  <script>
    const input = document.getElementById('message');
    const count = document.getElementById('count');
    const form = document.getElementById('msgForm');

    input.addEventListener('input', () => {
      count.textContent = input.value.length;
      debouncedSend();
    });

    let debounceTimeout = null;
    function debouncedSend() {
      clearTimeout(debounceTimeout);
      debounceTimeout = setTimeout(() => {
        fetch('/message?message=' + encodeURIComponent(input.value), { method: 'GET' });
      }, 300);
    }

    form.addEventListener('submit', (e) => {
      e.preventDefault();
      fetch('/message?message=' + encodeURIComponent(input.value), { method: 'GET' })
        .then(res => {
          const btn = form.querySelector('.btn-send');
          const originalText = btn.textContent;
          btn.textContent = 'Sent!';
          btn.style.background = '#2ecc71';
          setTimeout(() => {
            btn.textContent = originalText;
            btn.style.background = '#3498db';
          }, 1000);
        });
    });

    function clearMessage() {
      input.value = '';
      count.textContent = 0;
      fetch('/message?message=', { method: 'GET' });
    }

    function goBack() {
      fetch('/exitmessage').then(() => {
        window.location.href = '/';
      });
    }
  </script>
</body></html>
)rawliteral";

// --- MEDIA PLAYER PAGE (stored in flash to save RAM) ---
const char MEDIA_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html>
<head>
  <title>Kammo Media Player</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <style>
    *{box-sizing:border-box}
    body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;text-align:center;background:#0c1929;color:#e8f4fc;padding:16px;margin:0}
    h1{color:#e67e22;font-size:22px;margin:0 0 16px}
    h3{color:#3498db;font-size:14px;margin:0 0 10px;text-transform:uppercase;letter-spacing:.5px}
    .card{background:rgba(26,45,71,.75);border:1px solid rgba(255,255,255,.08);border-radius:12px;padding:18px;max-width:460px;margin:12px auto;box-shadow:0 8px 32px rgba(0,0,0,.3)}
    .drop{border:2px dashed #2d4a6f;border-radius:8px;padding:22px 12px;cursor:pointer;transition:border-color .2s,background .2s}
    .drop:hover,.drop.over{border-color:#3498db;background:rgba(52,152,219,.07)}
    .drop input{display:none}
    .drop p{margin:0;font-size:13px;color:#a0b2c6}
    .drop p span{color:#3498db;font-weight:600}
    .preview-wrap{display:inline-block;border:2px solid #3498db;border-radius:6px;overflow:hidden;margin:10px 0;box-shadow:0 0 12px rgba(52,152,219,.3)}
    #preview{display:block;width:384px;height:192px;image-rendering:pixelated;background:#000}
    .row{display:flex;align-items:center;justify-content:center;gap:8px;flex-wrap:wrap;margin:8px 0;font-size:13px;color:#a0b2c6}
    .row input[type=number]{width:56px;padding:4px 6px;background:#102035;border:1px solid #2d4a6f;border-radius:4px;color:#e8f4fc;font-size:13px;text-align:center}
    .row input[type=checkbox]{width:16px;height:16px;accent-color:#3498db}
    .btn{display:inline-block;padding:11px 18px;font-size:14px;font-weight:700;border:none;border-radius:8px;cursor:pointer;color:#fff;margin:4px;transition:opacity .15s,transform .1s}
    .btn:active{transform:scale(.97)}
    .btn:hover{opacity:.87}
    .btn:disabled{opacity:.35;cursor:not-allowed}
    .send{background:#2ecc71}
    .stream{background:#e67e22}
    .stopit{background:#e74c3c;display:none}
    .back{background:#34495e}
    .status{font-size:12px;color:#f39c12;min-height:18px;margin:6px 0}
    .stats{font-size:11px;color:#627d98;min-height:16px}
    #videoEl{display:none}
    #offscreen{display:none}
  </style>
</head>
<body>
  <h1>📺 Kammo Media Player</h1>

  <div class="card">
    <h3>Upload Image or Video</h3>
    <div class="drop" id="dropZone" onclick="document.getElementById('fileIn').click()">
      <input type="file" id="fileIn" accept="image/*,video/*">
      <p id="fileLabel">📁 <span>Click to browse</span> or drag &amp; drop<br>Images &amp; short videos supported</p>
    </div>
    <video id="videoEl" muted playsinline></video>
  </div>

  <div class="card" id="cropCard" style="display:none">
    <h3>Select Area to Send</h3>
    <div style="position:relative; display:inline-block; max-width:100%; margin:8px 0;">
      <canvas id="sourceCanvas" style="max-width:100%; border:1px solid #2d4a6f; border-radius:6px; cursor:move; display:block; touch-action:none;"></canvas>
    </div>
    <div style="font-size:11px; color:#a0b2c6; margin-top:4px;">Drag inside the box to move. Drag the corners to resize.</div>
  </div>

  <div class="card" id="previewCard" style="display:none">
    <h3>OLED Preview — 128 &times; 64 px</h3>
    <div class="preview-wrap"><canvas id="preview" width="128" height="64"></canvas></div>
    <div class="row">
      <input type="checkbox" id="dither" checked>
      <label for="dither">Floyd-Steinberg Dithering (better quality)</label>
    </div>
    <div class="row" id="fpsRow" style="display:none">
      <label>Target FPS:</label>
      <input type="number" id="fpsIn" value="5" min="1" max="12">
      <span style="color:#627d98">(higher = may lag)</span>
    </div>
    <div class="status" id="status">Ready</div>
    <div>
      <button class="btn send" id="sendBtn" onclick="sendStill()">Send to OLED</button>
      <button class="btn stream" id="streamBtn" onclick="startStream()" style="display:none">&#9654; Stream Video</button>
      <button class="btn stopit" id="stopBtn" onclick="stopStream()">&#9646;&#9646; Stop</button>
    </div>
    <div class="stats" id="stats"></div>
  </div>

  <div class="card">
    <button class="btn back" onclick="exitMedia()">&#8592; Back to Main Screen</button>
  </div>

  <canvas id="offscreen" width="128" height="64"></canvas>

  <script>
    const preview  = document.getElementById('preview');
    const pctx     = preview.getContext('2d');
    const offscreen= document.getElementById('offscreen');
    const octx     = offscreen.getContext('2d');
    const videoEl  = document.getElementById('videoEl');
    const statusEl = document.getElementById('status');
    const statsEl  = document.getElementById('stats');
    const dropZone = document.getElementById('dropZone');

    const sourceCanvas = document.getElementById('sourceCanvas');
    const sctx         = sourceCanvas.getContext('2d');
    let cropX = 0, cropY = 0, cropW = 128, cropH = 64;
    let dragMode = null;
    let startPointer = { x: 0, y: 0 };
    let startCrop = { x: 0, y: 0, w: 0, h: 0 };

    let isVideo=false, currentImg=null, streamTimer=null;
    let framesSent=0, streamStart=0;

    dropZone.addEventListener('dragover', e=>{e.preventDefault();dropZone.classList.add('over');});
    dropZone.addEventListener('dragleave', ()=>dropZone.classList.remove('over'));
    dropZone.addEventListener('drop', e=>{e.preventDefault();dropZone.classList.remove('over');handleFile(e.dataTransfer.files[0]);});
    document.getElementById('fileIn').addEventListener('change', e=>handleFile(e.target.files[0]));
    document.getElementById('dither').addEventListener('change', ()=>{if(!isVideo&&currentImg)renderSource(currentImg);});

    sourceCanvas.addEventListener('pointerdown', onPointerDown);
    sourceCanvas.addEventListener('touchstart', onPointerDown, { passive: false });

    function handleFile(file) {
      if (!file) return;
      document.getElementById('fileLabel').innerHTML = '&#128206; <b>' + file.name + '</b>';
      document.getElementById('previewCard').style.display = 'block';
      document.getElementById('cropCard').style.display = 'block';
      isVideo = file.type.startsWith('video/');
      document.getElementById('sendBtn').style.display   = isVideo ? 'none'         : 'inline-block';
      document.getElementById('streamBtn').style.display = isVideo ? 'inline-block' : 'none';
      document.getElementById('fpsRow').style.display    = isVideo ? 'flex'         : 'none';
      if (isVideo) {
        currentImg = null;
        videoEl.src = URL.createObjectURL(file);
        videoEl.load();
        videoEl.addEventListener('loadeddata', ()=>{
          videoEl.currentTime = 0;
          videoEl.addEventListener('seeked', ()=>{
            initCrop(videoEl);
            renderSource(videoEl);
          }, {once:true});
        }, {once:true});
      } else {
        const img = new Image();
        const url = URL.createObjectURL(file);
        img.onload = ()=>{
          currentImg = img;
          initCrop(img);
          renderSource(img);
          URL.revokeObjectURL(url);
        };
        img.src = url;
      }
    }

    function initCrop(src) {
      const imgW = src.naturalWidth || src.videoWidth || 128;
      const imgH = src.naturalHeight || src.videoHeight || 64;
      sourceCanvas.width = imgW;
      sourceCanvas.height = imgH;
      
      if (imgW / imgH > 2) {
        cropH = imgH;
        cropW = imgH * 2;
        cropX = Math.floor((imgW - cropW) / 2);
        cropY = 0;
      } else {
        cropW = imgW;
        cropH = Math.floor(imgW / 2);
        cropX = 0;
        cropY = Math.floor((imgH - cropH) / 2);
      }
    }

    function getPointerPos(e) {
      const rect = sourceCanvas.getBoundingClientRect();
      const clientX = (e.touches && e.touches.length > 0) ? e.touches[0].clientX : e.clientX;
      const clientY = (e.touches && e.touches.length > 0) ? e.touches[0].clientY : e.clientY;
      const x = ((clientX - rect.left) / rect.width) * sourceCanvas.width;
      const y = ((clientY - rect.top) / rect.height) * sourceCanvas.height;
      return { x, y };
    }

    function onPointerDown(e) {
      if (!currentImg && !isVideo) return;
      e.preventDefault();
      
      const pos = getPointerPos(e);
      const rect = sourceCanvas.getBoundingClientRect();
      const handleRadius = 20 * (sourceCanvas.width / rect.width);
      
      const distNW = Math.hypot(pos.x - cropX, pos.y - cropY);
      const distNE = Math.hypot(pos.x - (cropX + cropW), pos.y - cropY);
      const distSE = Math.hypot(pos.x - (cropX + cropW), pos.y - (cropY + cropH));
      const distSW = Math.hypot(pos.x - cropX, pos.y - (cropY + cropH));

      if (distNW < handleRadius) dragMode = 'nw';
      else if (distNE < handleRadius) dragMode = 'ne';
      else if (distSE < handleRadius) dragMode = 'se';
      else if (distSW < handleRadius) dragMode = 'sw';
      else if (pos.x >= cropX && pos.x <= cropX + cropW && pos.y >= cropY && pos.y <= cropY + cropH) {
        dragMode = 'move';
      } else {
        dragMode = null;
        return;
      }

      startPointer = pos;
      startCrop = { x: cropX, y: cropY, w: cropW, h: cropH };
      
      window.addEventListener('pointermove', onPointerMove, { passive: false });
      window.addEventListener('pointerup', onPointerUp);
      window.addEventListener('touchmove', onPointerMove, { passive: false });
      window.addEventListener('touchend', onPointerUp);
    }

    function onPointerMove(e) {
      if (!dragMode) return;
      e.preventDefault();
      
      const pos = getPointerPos(e);
      const dx = pos.x - startPointer.x;
      const dy = pos.y - startPointer.y;
      
      const W = sourceCanvas.width;
      const H = sourceCanvas.height;
      
      if (dragMode === 'move') {
        cropX = Math.max(0, Math.min(startCrop.x + dx, W - cropW));
        cropY = Math.max(0, Math.min(startCrop.y + dy, H - cropH));
      } else if (dragMode === 'se') {
        let newW = startCrop.w + dx;
        newW = Math.max(20, Math.min(newW, W - startCrop.x, (H - startCrop.y) * 2));
        cropW = newW;
        cropH = newW / 2;
      } else if (dragMode === 'sw') {
        let newW = startCrop.w - dx;
        newW = Math.max(20, Math.min(newW, startCrop.x + startCrop.w, (H - startCrop.y) * 2));
        cropX = startCrop.x + startCrop.w - newW;
        cropW = newW;
        cropH = newW / 2;
      } else if (dragMode === 'ne') {
        let newW = startCrop.w + dx;
        newW = Math.max(20, Math.min(newW, W - startCrop.x, (startCrop.y + startCrop.h) * 2));
        cropY = startCrop.y + startCrop.h - (newW / 2);
        cropW = newW;
        cropH = newW / 2;
      } else if (dragMode === 'nw') {
        let newW = startCrop.w - dx;
        newW = Math.max(20, Math.min(newW, startCrop.x + startCrop.w, (startCrop.y + startCrop.h) * 2));
        cropX = startCrop.x + startCrop.w - newW;
        cropY = startCrop.y + startCrop.h - (newW / 2);
        cropW = newW;
        cropH = newW / 2;
      }
      
      renderSource(isVideo ? videoEl : currentImg);
    }

    function onPointerUp() {
      dragMode = null;
      window.removeEventListener('pointermove', onPointerMove);
      window.removeEventListener('pointerup', onPointerUp);
      window.removeEventListener('touchmove', onPointerMove);
      window.removeEventListener('touchend', onPointerUp);
    }

    function drawSourceWithOverlay(src) {
      sctx.clearRect(0, 0, sourceCanvas.width, sourceCanvas.height);
      sctx.drawImage(src, 0, 0);

      sctx.fillStyle = 'rgba(0, 0, 0, 0.6)';
      sctx.fillRect(0, 0, sourceCanvas.width, sourceCanvas.height);

      if (cropW > 0 && cropH > 0) {
        sctx.drawImage(src, cropX, cropY, cropW, cropH, cropX, cropY, cropW, cropH);

        sctx.strokeStyle = '#3498db';
        sctx.lineWidth = Math.max(2, 2 * (sourceCanvas.width / 400));
        sctx.strokeRect(cropX, cropY, cropW, cropH);

        const r = Math.max(6, 6 * (sourceCanvas.width / 400));
        sctx.fillStyle = '#ffffff';
        sctx.strokeStyle = '#3498db';
        sctx.lineWidth = Math.max(2, 2 * (sourceCanvas.width / 400));
        const corners = [
          [cropX, cropY],
          [cropX + cropW, cropY],
          [cropX + cropW, cropY + cropH],
          [cropX, cropY + cropH]
        ];
        for (const [cx, cy] of corners) {
          sctx.beginPath();
          sctx.arc(cx, cy, r, 0, 2 * Math.PI);
          sctx.fill();
          sctx.stroke();
        }
      }
    }

    function renderSource(src) {
      drawSourceWithOverlay(src);

      octx.clearRect(0,0,128,64);
      octx.drawImage(src, cropX, cropY, cropW, cropH, 0, 0, 128, 64);
      
      const id = octx.getImageData(0,0,128,64);
      const mono = document.getElementById('dither').checked ? floydSteinberg(id) : threshold(id);
      pctx.fillStyle='#000'; pctx.fillRect(0,0,128,64);
      pctx.fillStyle='#fff';
      for (let i=0;i<8192;i++) if(mono[i]) pctx.fillRect(i%128, Math.floor(i/128), 1, 1);
      return mono;
    }

    function threshold(id) {
      const d=id.data, r=new Uint8Array(8192);
      for(let i=0;i<8192;i++) r[i]=(0.299*d[i*4]+0.587*d[i*4+1]+0.114*d[i*4+2])>128?1:0;
      return r;
    }

    function floydSteinberg(id) {
      const {data:d,width:W,height:H}=id;
      const g=new Float32Array(W*H);
      for(let i=0;i<W*H;i++) g[i]=0.299*d[i*4]+0.587*d[i*4+1]+0.114*d[i*4+2];
      const r=new Uint8Array(W*H);
      for(let y=0;y<H;y++) for(let x=0;x<W;x++) {
        const i=y*W+x, old=g[i], nv=old>127?255:0, e=old-nv;
        r[i]=nv>0?1:0;
        if(x+1<W)           g[i+1]       +=e*7/16;
        if(y+1<H){
          if(x>0)           g[i+W-1]     +=e*3/16;
          g[i+W]       +=e*5/16;
          if(x+1<W)         g[i+W+1]     +=e/16;
        }
      }
      return r;
    }

    function monoToHex(mono) {
      const buf=new Uint8Array(1024);
      for(let pg=0;pg<8;pg++) for(let col=0;col<128;col++) {
        let b=0;
        for(let bit=0;bit<8;bit++) if(mono[(pg*8+bit)*128+col]) b|=(1<<bit);
        buf[pg*128+col]=b;
      }
      return Array.from(buf).map(b=>b.toString(16).padStart(2,'0')).join('');
    }

    async function postFrame(mono) {
      await fetch('/upload-frame',{method:'POST',headers:{'Content-Type':'text/plain'},body:monoToHex(mono)});
    }

    async function sendStill() {
      statusEl.textContent='Sending...';
      document.getElementById('sendBtn').disabled=true;
      const mono = renderSource(currentImg);
      await postFrame(mono);
      statusEl.innerHTML = '&#10003; Sent to OLED!';
      document.getElementById('sendBtn').disabled=false;
    }

    function startStream() {
      if(streamTimer) return;
      const fps=Math.max(1,parseInt(document.getElementById('fpsIn').value)||5);
      framesSent=0; streamStart=Date.now();
      document.getElementById('streamBtn').style.display='none';
      document.getElementById('stopBtn').style.display='inline-block';
      statusEl.textContent='▶ Streaming...';
      videoEl.play();
      let busy=false;
      streamTimer=setInterval(async()=>{
        if(busy||videoEl.paused||videoEl.ended){if(videoEl.ended)stopStream();return;}
        busy=true;
        const mono=renderSource(videoEl);
        await postFrame(mono);
        framesSent++;
        const sec=(Date.now()-streamStart)/1000;
        statsEl.textContent='Frames: '+framesSent+' | FPS: '+(framesSent/sec).toFixed(1);
        busy=false;
      }, Math.round(1000/fps));
    }

    function stopStream() {
      if(streamTimer){clearInterval(streamTimer);streamTimer=null;}
      videoEl.pause();
      document.getElementById('streamBtn').style.display='inline-block';
      document.getElementById('stopBtn').style.display='none';
      statusEl.textContent='Stopped';
    }

    function exitMedia() {
      stopStream();
      fetch('/exitmedia').then(()=>{window.location.href='/';});
    }
  </script>
</body></html>
)rawliteral";

void loadConfig() {
  prefs.begin("Kammo", true);
  wifiSsid     = prefs.getString("ssid", "");
  wifiPass     = prefs.getString("pass", "");
  apiKey       = "45fcf5807a5920e2006c2b8a077d423f"; 
  city         = "Ranchi";
  countryCode  = "IN";
  tzString     = "IST-5:30";
  prefs.end();
}

void saveConfig(const String& s, const String& p) {
  prefs.begin("Kammo", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.end();
}

void handleMoodChange() {
  if (configServer.hasArg("val")) {
    currentMood = configServer.arg("val").toInt();
    Serial.print("Web UI changed mood to: ");
    Serial.println(currentMood);
    // Switch back to animation page so the expression is visible immediately
    currentMode = MODE_DESKBUDDY_MAIN;
    currentPage = 0;
    display.clearDisplay();
    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextWrap(true);
    screenNeedsUpdate = true;
  }
  configServer.send(200, "text/plain", "OK");
}

void handleLedModeChange() {
  if (configServer.hasArg("val")) {
    currentLedMode = configServer.arg("val").toInt();
    Serial.print("Web UI changed LED mode to: ");
    Serial.println(currentLedMode);
  }
  configServer.send(200, "text/plain", "OK");
}

void handleConfigRoot() {
  String html = R"rawliteral(<!DOCTYPE html><html>
<head>
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>Kammo Config Dashboard</title>
  <style>
    body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; max-width: 440px; margin: 20px auto; padding: 15px; background: #0c1929; color: #e8f4fc; }
    h1 { text-align: center; color: #3498db; margin-bottom: 25px; font-size: 28px; font-weight: 600; letter-spacing: 0.5px; }
    h3 { margin-top: 0; margin-bottom: 15px; color: #3498db; font-size: 18px; border-bottom: 1px solid rgba(255,255,255,0.08); padding-bottom: 8px; }
    .card { background: rgba(26, 45, 71, 0.7); border: 1px solid rgba(255,255,255,0.08); border-radius: 12px; padding: 20px; margin-bottom: 20px; box-shadow: 0 4px 20px rgba(0,0,0,0.25); backdrop-filter: blur(8px); }
    .grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 12px; }
    .btn-mood { padding: 10px; background: #1a2d47; border: 1px solid #2d4a6f; border-radius: 6px; color: #e8f4fc; cursor: pointer; font-size: 13px; font-weight: bold; transition: all 0.2s; }
    .btn-mood:hover { background: #3498db; border-color: #3498db; }
    .btn-nav { width: 100%; padding: 12px; font-size: 15px; font-weight: bold; border: none; border-radius: 6px; cursor: pointer; color: white; margin-top: 8px; transition: all 0.2s; }
    input, select { width: 100%; padding: 10px; margin: 6px 0 12px 0; border: 1px solid #2d4a6f; border-radius: 6px; box-sizing: border-box; background: #102035; color: #e8f4fc; font-size: 14px; outline: none; }
    input:focus, select:focus { border-color: #3498db; }
    label { font-size: 13px; color: #a0b2c6; font-weight: 500; }
    .flex-row { display: flex; align-items: center; gap: 8px; margin-bottom: 12px; }
    .flex-row input[type="checkbox"] { width: auto; margin: 0; }
  </style>
</head>
<body>
  <h1>Kammo Controller</h1>
  
  <div class="card">
    <h3>Kammo Moods</h3>
    <div class="grid-3">
      <button class="btn-mood" onclick="fetch('/mood?val=0')">Normal</button>
      <button class="btn-mood" onclick="fetch('/mood?val=1')">Happy</button>
      <button class="btn-mood" onclick="fetch('/mood?val=2')">Surprise</button>
      <button class="btn-mood" onclick="fetch('/mood?val=3')">Sleepy</button>
      <button class="btn-mood" onclick="fetch('/mood?val=4')">Angry</button>
      <button class="btn-mood" onclick="fetch('/mood?val=5')">Sad</button>
      <button class="btn-mood" onclick="fetch('/mood?val=6')">Excited</button>
      <button class="btn-mood" onclick="fetch('/mood?val=7')">Love</button>
      <button class="btn-mood" onclick="fetch('/mood?val=8')">Suspicious</button>
    </div>
  </div>

  <div class="card">
    <h3>LED Controller</h3>
    <div class="grid-3" style="grid-template-columns: repeat(2, 1fr); gap: 8px; margin-bottom: 4px;">
      <button class="btn-mood" style="background:#2980b9; border-color:#2980b9;" onclick="fetch('/ledmode?val=1')">First LED ON</button>
      <button class="btn-mood" style="background:#2980b9; border-color:#2980b9;" onclick="fetch('/ledmode?val=2')">Second LED ON</button>
      <button class="btn-mood" style="background:#27ae60; border-color:#27ae60;" onclick="fetch('/ledmode?val=3')">Both LEDs ON</button>
      <button class="btn-mood" style="background:#d35400; border-color:#d35400;" onclick="fetch('/ledmode?val=4')">Alternating Blink</button>
      <button class="btn-mood" style="background:#8e44ad; border-color:#8e44ad;" onclick="fetch('/ledmode?val=5')">Blink First LED</button>
      <button class="btn-mood" style="background:#8e44ad; border-color:#8e44ad;" onclick="fetch('/ledmode?val=6')">Blink Second LED</button>
      <button class="btn-mood" style="background:#c0392b; border-color:#c0392b; grid-column: span 2;" onclick="fetch('/ledmode?val=0')">All LEDs OFF</button>
    </div>
  </div>

  <div class="card">
    <h3>Digital Canvas & Messages</h3>
    <button class="btn-nav" onclick="window.location.href='/canvas'" style="background:#2ecc71;">Open Drawing Canvas</button>
    <button class="btn-nav" onclick="window.location.href='/message-board'" style="background:#9b59b6;">Open Message Board</button>
    <button class="btn-nav" onclick="window.location.href='/media'" style="background:#8e44ad;">&#128250; Media Player</button>
    <button class="btn-nav" onclick="fetch('/startdinogame').then(()=>{ window.location.href='/dinogame'; })" style="background:#f39c12;">Play Chrome Dino 🦖</button>
    <button class="btn-nav" onclick="fetch('/stopgame').then(()=>window.location.href='/')" style="background:#c0392b;">Stop Game</button>
  </div>

  <div class="card">
    <h3>WiFi Settings</h3>
    <form action="/save" method="POST">
      <label>WiFi SSID</label>
      <input name="ssid" placeholder="Enter network name">
      <label>WiFi Password</label>
      <input name="pass" type="password" placeholder="Enter network password">
      <button class="btn-nav" type="submit" style="background:#e74c3c;">Save & Restart</button>
    </form>
  </div>
</body></html>)rawliteral";
  configServer.send(200, "text/html", html);
}

void handleConfigSave() {
  saveConfig(configServer.arg("ssid"), configServer.arg("pass"));
  configServer.send(200, "text/html", "Saved! Rebooting...");
  delay(2000); ESP.restart();
}

// --- FORWARD DECLARATIONS (needed because startConfigPortal references
//     handlers that are defined later in the file) ---
void handleCanvasPage();
void handleDraw();
void handleClear();
void handleExitCanvas();
void handleMessageBoardPage();
void handleMessage();
void handleExitMessageBoard();
void handleStopGame();
void handleMediaPage();
void handleUploadFrame();
void handleExitMedia();
void handleStartDinoGame();
void handleDinoGamePage();
void handleStopDinoGame();
void handleLedModeChange();

void startConfigPortal() {
  inConfigMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);
  
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP()); 
  
  configServer.on("/", handleConfigRoot);
  configServer.on("/save", handleConfigSave);
  configServer.on("/mood", handleMoodChange);
  configServer.on("/canvas", handleCanvasPage);
  configServer.on("/draw", handleDraw);
  configServer.on("/clear", handleClear);
  configServer.on("/exitcanvas", handleExitCanvas);
  configServer.on("/message-board", handleMessageBoardPage);
  configServer.on("/message", handleMessage);
  configServer.on("/exitmessage", handleExitMessageBoard);
  configServer.on("/stopgame", handleStopGame);
  configServer.on("/startdinogame", handleStartDinoGame);
  configServer.on("/dinogame", handleDinoGamePage);
  configServer.on("/stopdinogame", handleStopDinoGame);
  configServer.on("/ledmode", handleLedModeChange);
  configServer.on("/media", handleMediaPage);
  configServer.on("/upload-frame", handleUploadFrame);
  configServer.on("/exitmedia", handleExitMedia);
  configServer.begin();
  
  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(0, 0);
  display.print("Portal Active\n\nSSID: Kammo\nIP: 192.168.4.1");
  display.display();
}

const unsigned char* getBigIcon(String w) { if (w == "Clear") return bmp_clear; if (w == "Rain" || w == "Drizzle") return bmp_rain; return bmp_clouds; }
const unsigned char* getMiniIcon(String w) { if (w == "Clear") return mini_sun; if (w == "Rain" || w == "Drizzle") return mini_rain; return mini_cloud; }

void playSound(int duration) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration);                
  digitalWrite(BUZZER_PIN, LOW);  
}

void sound_click() { playSound(50); }
void sound_happy() { playSound(100); delay(50); playSound(150); }
void sound_sad() { playSound(200); }
void sound_surprise() { playSound(100); delay(50); playSound(100); }

void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();
  
  if (currentPinState && !lastPinState) { 
    pressStartTime = now; 
    isLongPressHandled = false; 
  }
  else if (currentPinState && lastPinState) {
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      Serial.println("TAP: Long press registered! Changing Expression.");
      
      if (currentPage == 0) { 
        currentMood++; 
        if (currentMood > MOOD_SUSPICIOUS) currentMood = 0; 
        
        switch(currentMood) {
          case MOOD_HAPPY: sound_happy(); break;
          case MOOD_SAD:   sound_sad(); break;
          default:         sound_click(); break;
        }
      } 
      else if (currentPage == 1) { currentPage = 3; sound_click(); }
      else if (currentPage == 2) { currentPage = 4; sound_click(); }
      
      isLongPressHandled = true; 
      lastPageSwitch = now; 
    }
  }
  else if (!currentPinState && lastPinState) {
    if ((now - pressStartTime < LONG_PRESS_TIME) && !isLongPressHandled) { 
      tapCounter++; 
      lastTapTime = now; 
    }
  }
  
  lastPinState = currentPinState;
  
  if (tapCounter > 0 && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    if (tapCounter == 2) { 
      highBrightness = !highBrightness; 
      display.dim(!highBrightness);
    }
    else if (tapCounter == 1) { 
      sound_click();
      if (currentPage == 3) currentPage = 1; 
      else if (currentPage == 4) currentPage = 2; 
      else { 
        currentPage++; 
        if (currentPage > 2) currentPage = 0; 
      } 
    }
    tapCounter = 0; 
    lastPageSwitch = now; 
  }
}

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin("http://api.openweathermap.org/data/2.5/weather?q=" + city + "," + countryCode + "&appid=" + apiKey + "&units=metric");
  if (http.GET() == 200) {
    JSONVar myObj = JSON.parse(http.getString());
    if (JSON.typeof(myObj) != "undefined") {
      temperature = double(myObj["main"]["temp"]); feelsLike = double(myObj["main"]["feels_like"]);
      humidity = int(myObj["main"]["humidity"]); weatherMain = (const char*)myObj["weather"][0]["main"];
      weatherDesc = (const char*)myObj["weather"][0]["description"];
      if (weatherMain == "Clear") currentMood = MOOD_HAPPY; else if (weatherMain == "Rain") currentMood = MOOD_SAD; else currentMood = MOOD_NORMAL;
    }
  }
  http.end();
  http.begin("http://api.openweathermap.org/data/2.5/forecast?q=" + city + "," + countryCode + "&appid=" + apiKey + "&units=metric");
  if (http.GET() == 200) {
    JSONVar fo = JSON.parse(http.getString());
    if (JSON.typeof(fo) != "undefined") {
      time_t nowTime; time(&nowTime);
      struct tm t; localtime_r(&nowTime, &t);
      const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
      int idxs[3] = { 7, 15, 23 };
      for (int i = 0; i < 3; i++) {
        fcast[i].temp = (int)double(fo["list"][idxs[i]]["main"]["temp"]);
        fcast[i].iconType = (const char*)fo["list"][idxs[i]]["weather"][0]["main"];
        fcast[i].dayName = days[(t.tm_wday + i + 1) % 7];
      }
    }
  }
  http.end();
}

// --- REMOVED DEAD EYE CODE & CONFIGURED STATE MACHINE FOR ROBOEYES ---
void drawEmoPage() {
  static int lastAppliedMood = -1;

  // Change configuration states ONLY when the mood shifts
  if (currentMood != lastAppliedMood) {
    lastAppliedMood = currentMood;
    
    // Clear pre-existing parameters
    roboEyes.setMood(DEFAULT);
    roboEyes.setCuriosity(OFF);
    
    switch (currentMood) {
      case MOOD_NORMAL:
        roboEyes.setMood(DEFAULT);
        break;
      case MOOD_HAPPY:
        roboEyes.setMood(HAPPY);
        break;
      case MOOD_SURPRISED:
        roboEyes.setMood(DEFAULT);
        roboEyes.setCuriosity(ON);
        break;
      case MOOD_SLEEPY:
        roboEyes.setMood(TIRED);
        break;
      case MOOD_ANGRY:
        roboEyes.setMood(ANGRY);
        break;
      case MOOD_SAD:
        roboEyes.setMood(TIRED);
        break;
      case MOOD_EXCITED:
        roboEyes.setMood(HAPPY);
        roboEyes.anim_laugh();
        break;
      case MOOD_LOVE:
        roboEyes.setMood(HAPPY);
        roboEyes.anim_laugh();
        break;
      case MOOD_SUSPICIOUS:
        roboEyes.anim_confused();
        break;
    }
  }
  
  // Directly write calculations to screen buffer safely
  roboEyes.update();
}

void drawClock() {
  time_t nowTime; time(&nowTime);
  struct tm t; localtime_r(&nowTime, &t);
  
  if (t.tm_year < (2016 - 1900)) { 
    display.setFont(NULL); display.setCursor(10, 10); display.print("System Time Sync:");
    display.setCursor(10, 26);
    if (WiFi.status() == WL_CONNECTED) {
      display.print("WiFi: Connected!"); display.setCursor(10, 38); display.print("Syncing with NTP...");
      static unsigned long lastNtpTrigger = 0;
      if (millis() - lastNtpTrigger > 5000) { lastNtpTrigger = millis(); configTime(0, 0, ntpServer); }
    } else {
      display.print("WiFi: Disconnected"); display.setCursor(10, 38); display.print("SSID Check Required");
    }
    return; 
  }
  
  String ampm = (t.tm_hour >= 12) ? "PM" : "AM";
  int h12 = t.tm_hour % 12; if (h12 == 0) h12 = 12;
  
  display.setFont(NULL); display.setCursor(114, 0); display.print(ampm);
  display.setFont(&FreeSansBold18pt7b);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", h12, t.tm_min);
  int16_t x1, y1; uint16_t w, h; 
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 42); display.print(timeStr);
  
  display.setFont(&FreeSans9pt7b);
  char dateStr[20]; strftime(dateStr, 20, "%a, %b %d", &t);
  display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 62); display.print(dateStr);
}

void drawWeatherCard() {
  display.drawBitmap(96, 0, getBigIcon(weatherMain), 32, 32, SSD1306_WHITE);
  display.setFont(&FreeSansBold9pt7b); display.setCursor(0, 14); display.print(city.substring(0,8));
  display.setFont(&FreeSansBold18pt7b); display.setCursor(0, 48); display.print((int)temperature);
  display.setFont(NULL); display.drawBitmap(88, 32, bmp_tiny_drop, 8, 8, SSD1306_WHITE);
  display.setCursor(100, 32); display.print(humidity); display.print("%");
  display.drawLine(0, 52, 128, 52, SSD1306_WHITE); display.setCursor(0, 55); display.print(weatherDesc);
}

void drawWorldClock() {
  time_t nowTime; time(&nowTime);
  time_t indiaEpoch = nowTime + (5 * 3600) + (30 * 60);
  struct tm* indiatm = gmtime(&indiaEpoch);
  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK); display.setCursor(32, 4); display.print("WORLD CLOCK");
  display.setTextColor(SSD1306_WHITE); display.setCursor(16, 22); display.print("INDIA");
  display.setFont(&FreeSansBold9pt7b); char iStr[10]; sprintf(iStr, "%02d:%02d", indiatm->tm_hour, indiatm->tm_min);
  display.setCursor(5, 46); display.print(iStr);
}

void drawForecastPage() {
  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK); display.setCursor(20, 4); display.print("3-DAY FORECAST");
  display.setTextColor(SSD1306_WHITE);
  for (int i = 0; i < 3; i++) {
    int cx = (i * 43) + 21;
    display.setFont(NULL); display.setCursor(cx - 12, 20); display.print(fcast[i].dayName);
    display.drawBitmap(cx - 8, 28, getMiniIcon(fcast[i].iconType), 16, 16, SSD1306_WHITE);
  }
}

void playBootAnimation() {
  for (int r = 0; r < 80; r += 6) { display.clearDisplay(); display.fillCircle(64, 32, r, SSD1306_WHITE); display.display(); delay(10); }
  display.clearDisplay(); display.setFont(&FreeSansBold9pt7b); display.setCursor(35, 36); display.print("Arshi"); display.display(); delay(1500);
}

// --- ZERO OVERHEAD WEB STREAMING VIA PROGMEM FLAG ---
void handleCanvasPage() {
  currentMode = MODE_CANVAS;
  display.clearDisplay();
  screenNeedsUpdate = true; 
  configServer.send(200, "text/html", CANVAS_HTML);
}

void handleDraw() {
  if (currentMode != MODE_CANVAS) currentMode = MODE_CANVAS;
  if (configServer.hasArg("data")) {
    String data = configServer.arg("data");
    int startIdx = 0;
    while (startIdx < data.length()) {
      int endIdx = data.indexOf(';', startIdx);
      if (endIdx == -1) endIdx = data.length();
      String segment = data.substring(startIdx, endIdx);
      int c1 = segment.indexOf(','); int c2 = segment.indexOf(',', c1 + 1); int c3 = segment.indexOf(',', c2 + 1);
      if (c1 != -1 && c2 != -1 && c3 != -1) {
        display.drawLine(segment.substring(0, c1).toInt(), segment.substring(c1 + 1, c2).toInt(), segment.substring(c2 + 1, c3).toInt(), segment.substring(c3 + 1).toInt(), SSD1306_WHITE);
        screenNeedsUpdate = true;   
      }
      startIdx = endIdx + 1;
    } 
  }
  configServer.send(200, "text/plain", "OK");
}

void handleClear() {
  display.clearDisplay();
  display.display();
  configServer.send(200, "text/plain", "Cleared");
}

void handleExitCanvas() {
  currentMode = MODE_DESKBUDDY_MAIN;
  display.clearDisplay();
  screenNeedsUpdate = true;
  configServer.send(200, "text/plain", "Exited");
}

void updateMessageDisplay() {
  display.clearDisplay();
  display.setFont(NULL);
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  
  int16_t x = 0;
  int16_t y = 0;
  String line = "";
  String word = "";
  
  for (int i = 0; i < currentMessage.length(); i++) {
    word += currentMessage[i];
    if (currentMessage[i] == ' ' || i == currentMessage.length() - 1) {
      if (x + (line.length() + word.length()) * 12 > SCREEN_WIDTH) {
        display.setCursor(0, y);
        display.print(line);
        y += 16;
        line = word;
        x = word.length() * 12;
      } else {
        line += word;
        x += word.length() * 12;
      }
      word = "";
    }
    if (y > SCREEN_HEIGHT - 16) break;
  }
  display.setCursor(0, y);
  display.print(line);
  display.display();
}

void handleMessageBoardPage() {
  currentMode = MODE_TEXT_DISPLAY;
  display.clearDisplay();
  display.setFont(NULL);
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Type on\nwebsite...");
  display.display();
  configServer.send(200, "text/html", TEXT_HTML);
}

void handleMessage() {
  if (currentMode != MODE_TEXT_DISPLAY) {
    currentMode = MODE_TEXT_DISPLAY;
  }
  // Support both GET (ajax live update) and POST (form action)
  if (configServer.hasArg("message")) {
    currentMessage = configServer.arg("message");
    Serial.println("Received new message: " + currentMessage);
    updateMessageDisplay();
  }
  configServer.send(200, "text/html", "<html><body><h1>Message Sent!</h1><br><a href='/message-board'>Go Back</a></body></html>");
}

void handleExitMessageBoard() {
  currentMode = MODE_DESKBUDDY_MAIN;
  display.clearDisplay();
  screenNeedsUpdate = true;
  configServer.send(200, "text/plain", "Exited");
}

// --- MEDIA PLAYER HANDLERS ---
void handleMediaPage() {
  currentMode = MODE_MEDIA;
  display.clearDisplay();
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(18, 20);
  display.print("Media Player");
  display.setCursor(8, 36);
  display.print("Upload from site...");
  display.display();
  configServer.send(200, "text/html", MEDIA_HTML);
}

void handleUploadFrame() {
  if (!configServer.hasArg("plain")) {
    configServer.send(400, "text/plain", "No data");
    return;
  }
  currentMode = MODE_MEDIA;
  String hexData = configServer.arg("plain");
  if (hexData.length() < 2048) {
    configServer.send(400, "text/plain", "Bad frame size");
    return;
  }
  // Write directly into the SSD1306 framebuffer (page format, 1024 bytes)
  uint8_t* buf = display.getBuffer();
  for (int i = 0; i < 1024; i++) {
    char h[3] = { hexData[i * 2], hexData[i * 2 + 1], '\0' };
    buf[i] = (uint8_t)strtol(h, NULL, 16);
  }
  display.display();
  configServer.send(200, "text/plain", "OK");
}

void handleExitMedia() {
  currentMode = MODE_DESKBUDDY_MAIN;
  currentPage = 0;
  display.clearDisplay();
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextWrap(true);
  display.setTextColor(SSD1306_WHITE);
  screenNeedsUpdate = true;
  lastPageSwitch = millis();
  configServer.send(200, "text/plain", "Exited");
}

// (Flappy Bird game functions removed)

void resetDinoGame() {
  dinoY        = 44.0;
  dinoVelY     = 0.0;
  cactusX      = 128.0;
  dinoSpeed    = 3.0;
  dinoScore    = 0;
  dinoGameOver = false;
  dinoStarted  = false;
  scoreCounted = false;
}

void updateDinoGame() {
  const float GRAVITY = 0.6;
  const float JUMP_VEL = -6.5;
  const int GROUND_Y = 56;
  const int DINO_H = 12;
  const int DINO_W = 10;
  const int DINO_X = 20;

  // Jump input from touch sensor (rising edge)
  bool touchNow = digitalRead(TOUCH_PIN);
  if (touchNow && !lastDinoTouchState && dinoY >= (GROUND_Y - DINO_H)) {
    dinoVelY = JUMP_VEL;
    sound_click();
  }
  lastDinoTouchState = touchNow;

  // Apply gravity
  dinoVelY += GRAVITY;
  dinoY += dinoVelY;

  // Ground collision
  if (dinoY >= (GROUND_Y - DINO_H)) {
    dinoY = GROUND_Y - DINO_H;
    dinoVelY = 0;
  }

  // Move cactus
  cactusX -= dinoSpeed;

  // Cactus passed - score and speed increase
  if (cactusX <= DINO_X && !scoreCounted) {
    dinoScore++;
    scoreCounted = true;
    sound_click();
    
    // Increase speed progressively as score increases
    dinoSpeed = 3.0 + (dinoScore * 0.15);
    if (dinoSpeed > 7.5) dinoSpeed = 7.5; // Capped to keep it humanly playable
  }

  // Reset cactus off screen
  if (cactusX < -8) {
    cactusX = 128.0 + random(0, 45); // Randomize spacing
    scoreCounted = false; // Reset scoring flag for new cactus
  }

  // Collision detection
  int cx = (int)cactusX;
  if (DINO_X + DINO_W > cx && DINO_X < cx + 6) {
    if (dinoY + DINO_H > 44) {
      dinoGameOver = true;
      sound_sad();
    }
  }
}

void drawDinoGame() {
  display.clearDisplay();

  const int GROUND_Y = 56;
  const int DINO_X = 20;

  // Draw Ground
  display.drawFastHLine(0, GROUND_Y, 128, SSD1306_WHITE);

  if (!dinoStarted) {
    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(32, 18);
    display.print("CHROME DINO");
    display.setCursor(8, 34);
    display.print("Tap sensor to start!");
    
    // Draw static Dino
    display.fillRect(DINO_X + 2, 44 + 4, 6, 6, SSD1306_WHITE);
    display.fillRect(DINO_X + 4, 44, 6, 4, SSD1306_WHITE);
    display.fillRect(DINO_X + 6, 44 + 1, 4, 2, SSD1306_WHITE);
    display.drawPixel(DINO_X + 6, 44 + 1, SSD1306_BLACK);
    display.fillRect(DINO_X, 44 + 5, 2, 3, SSD1306_WHITE);
    display.drawLine(DINO_X + 3, 44 + 10, DINO_X + 3, 44 + 11, SSD1306_WHITE);
    display.drawLine(DINO_X + 6, 44 + 10, DINO_X + 6, 44 + 11, SSD1306_WHITE);
    
    display.display();
    return;
  }

  if (dinoGameOver) {
    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(35, 14);
    display.print("GAME OVER!");
    display.setCursor(32, 28);
    display.print("Score: ");
    display.print(dinoScore);
    display.setCursor(20, 44);
    display.print("Tap to restart");
    display.display();
    return;
  }

  // Draw Dino
  int dy = (int)dinoY;
  display.fillRect(DINO_X + 2, dy + 4, 6, 6, SSD1306_WHITE);
  display.fillRect(DINO_X + 4, dy, 6, 4, SSD1306_WHITE);
  display.fillRect(DINO_X + 6, dy + 1, 4, 2, SSD1306_WHITE);
  display.drawPixel(DINO_X + 6, dy + 1, SSD1306_BLACK);
  display.fillRect(DINO_X, dy + 5, 2, 3, SSD1306_WHITE);
  
  // Simple leg animation when running
  if (dy >= 44 && (millis() / 80) % 2 == 0) {
    display.drawLine(DINO_X + 3, dy + 10, DINO_X + 3, dy + 11, SSD1306_WHITE);
  } else {
    display.drawLine(DINO_X + 6, dy + 10, DINO_X + 6, dy + 11, SSD1306_WHITE);
  }

  // Draw Cactus (Saguaro shape)
  int cx = (int)cactusX;
  display.fillRect(cx + 2, 44, 2, 12, SSD1306_WHITE); // trunk
  display.fillRect(cx, 47, 2, 5, SSD1306_WHITE);      // left branch
  display.drawPixel(cx + 1, 47, SSD1306_WHITE);
  display.fillRect(cx + 4, 46, 2, 6, SSD1306_WHITE);   // right branch
  display.drawPixel(cx + 4, 46, SSD1306_WHITE);

  // Draw Score
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print(dinoScore);

  display.display();
}

void handleDinoGamePage() {
  String html = R"rawliteral(<!DOCTYPE html><html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Kammo Chrome Dino</title>
  <style>
    body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; text-align: center; background: #0c1929; color: #e8f4fc; padding: 20px; margin: 0; }
    .card { background: rgba(26, 45, 71, 0.75); border: 1px solid rgba(255,255,255,0.08); border-radius: 12px; padding: 24px; max-width: 400px; margin: 40px auto; box-shadow: 0 8px 32px rgba(0,0,0,0.3); }
    h2 { color: #f39c12; margin-top: 0; }
    p { color: #a0b2c6; }
    .btn { display: block; width: 100%; padding: 14px; font-size: 16px; font-weight: bold; border: none; border-radius: 8px; cursor: pointer; color: white; margin-top: 12px; transition: opacity 0.2s; }
    .btn:hover { opacity: 0.85; }
    .btn-stop { background: #e74c3c; }
    .btn-home { background: #34495e; }
  </style>
</head>
<body>
  <div class="card">
    <h2>🦖 Chrome Dino</h2>
    <p>Game is running on the OLED display!<br>Tap the <strong>touch sensor</strong> to jump.</p>
    <button class="btn btn-stop" onclick="stopGame()">Stop Game</button>
    <button class="btn btn-home" onclick="goHome()">Back to Main Screen</button>
  </div>
  <script>
    function stopGame() {
      fetch('/stopdinogame').then(() => { window.location.href = '/'; });
    }
    function goHome() {
      fetch('/stopdinogame').then(() => { window.location.href = '/'; });
    }
  </script>
</body></html>)rawliteral";
  configServer.send(200, "text/html", html);
}

void handleStartDinoGame() {
  currentMode = MODE_DINO_GAME;
  resetDinoGame();
  configServer.sendHeader("Location", "/dinogame");
  configServer.send(302, "text/plain", "");
}

void handleStopDinoGame() {
  handleStopGame();
}

void handleStopGame() {
  currentMode = MODE_DESKBUDDY_MAIN;
  currentPage = 0;
  display.clearDisplay();
  // Reset display state fully to prevent glitchy/oversized rendering
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextWrap(true);
  display.setTextColor(SSD1306_WHITE);
  screenNeedsUpdate = true;
  lastPageSwitch = millis();
  configServer.send(200, "text/plain", "Game stopped.");
}

// ============================================================
// BIRTHDAY ANIMATION CONFIGURATION
// To change the birthday date/time, edit the values below:
//   BDAY_MONTH  = 7  (July)
//   BDAY_DAY    = 2  (2nd)
//   BDAY_HOUR   = 0  (12 AM midnight, 24-hr format)
//   BDAY_MINUTE = 0  (at :00)
// The animation runs for exactly 1 minute (until :01).
// To TEST quickly, set BDAY_MONTH/DAY/HOUR/MINUTE to the
// current time values and watch it trigger for 60 seconds.
// ============================================================
#define BDAY_MONTH  7   // July  <-- CHANGE TO TEST
#define BDAY_DAY    2   // 2nd   <-- CHANGE TO TEST
#define BDAY_HOUR   0   // 12 AM <-- CHANGE TO TEST
#define BDAY_MINUTE 0   // :00   <-- CHANGE TO TEST

// Alarm clock animation (48x48, 29 frames)
const byte PROGMEM alarm_clock_frames[][288] = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,130,0,0,1,136,3,7,0,0,0,192,3,3,128,0,0,192,6,1,192,0,0,96,6,0,224,0,0,96,6,0,112,0,0,96,12,0,56,0,0,48,12,0,28,0,0,48,12,0,14,0,0,48,12,0,7,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,131,128,0,1,136,3,1,128,0,0,192,3,0,192,0,0,192,6,0,96,0,0,96,6,0,112,0,0,96,6,0,56,0,0,96,12,0,28,0,0,48,12,0,12,0,0,48,12,0,6,0,0,48,12,0,3,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,192,0,3,156,17,128,192,0,1,136,3,0,96,0,0,192,3,0,112,0,0,192,6,0,48,0,0,96,6,0,24,0,0,96,6,0,28,0,0,96,12,0,12,0,0,48,12,0,6,0,0,48,12,0,7,0,0,48,12,0,3,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,96,0,7,60,57,192,96,0,3,156,17,128,112,0,1,136,3,0,48,0,0,192,3,0,24,0,0,192,6,0,24,0,0,96,6,0,12,0,0,96,6,0,12,0,0,96,12,0,6,0,0,48,12,0,6,0,0,48,12,0,3,0,0,48,12,0,3,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,48,0,7,60,57,192,48,0,3,156,17,128,24,0,1,136,3,0,24,0,0,192,3,0,12,0,0,192,6,0,12,0,0,96,6,0,12,0,0,96,6,0,6,0,0,96,12,0,6,0,0,48,12,0,3,0,0,48,12,0,3,0,0,48,12,0,3,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,24,0,14,124,60,224,24,0,7,60,57,192,12,0,3,156,17,128,12,0,1,136,3,0,12,0,0,192,3,0,6,0,0,192,6,0,6,0,0,96,6,0,6,0,0,96,6,0,6,0,0,96,12,0,3,0,0,48,12,0,3,0,0,48,12,0,3,0,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,252,0,0,0,0,3,255,0,0,248,0,3,195,192,3,252,0,0,224,192,15,24,0,0,112,96,28,48,31,248,56,48,56,96,255,255,28,48,48,227,224,7,207,24,97,199,0,0,227,152,99,158,0,0,121,216,99,56,0,0,28,248,102,112,12,0,14,112,108,224,12,0,7,48,124,192,6,0,3,0,121,128,6,0,1,128,115,128,6,0,1,192,35,0,6,0,0,192,6,0,6,0,0,96,6,0,3,0,0,96,6,0,3,0,0,96,12,0,3,0,0,48,12,0,3,0,0,48,12,0,1,0,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,0,0,0,0,192,1,128,0,0,1,128,1,192,0,0,3,128,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,252,0,0,63,0,1,207,0,0,243,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,248,0,0,0,0,7,254,0,0,0,0,7,7,128,0,0,0,3,129,192,7,248,0,0,224,192,15,240,0,0,112,96,28,112,63,252,56,96,56,225,255,255,142,48,112,195,192,3,199,48,97,143,0,0,243,176,195,156,0,0,56,240,199,56,2,0,28,112,198,96,6,0,6,48,204,224,2,0,7,0,221,192,3,0,3,128,249,128,3,0,1,128,115,0,3,0,0,192,99,0,3,0,0,192,38,0,3,0,0,96,6,0,3,0,0,96,6,0,3,0,0,96,12,0,1,0,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,1,0,28,236,62,96,3,0,6,124,60,224,3,0,7,60,57,192,3,0,3,156,17,128,3,0,1,136,3,0,3,0,0,192,3,0,1,0,0,192,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,31,0,0,0,0,0,127,224,0,0,0,1,224,224,0,0,0,3,129,192,0,0,0,7,7,0,0,31,224,6,14,0,0,15,240,6,28,63,252,14,56,12,113,254,127,135,28,12,227,192,3,195,14,13,207,0,0,241,134,15,28,0,0,56,195,14,56,1,0,28,227,12,96,1,128,6,99,0,224,1,128,7,51,1,192,1,128,3,155,1,128,1,128,1,159,3,0,1,128,0,206,3,0,1,128,0,198,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,206,0,0,115,0,1,135,128,1,225,128,3,1,240,15,128,192,6,0,127,254,0,96,4,0,7,224,0,32,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,1,128,28,236,62,96,1,128,6,124,60,224,1,128,7,60,57,192,1,128,3,156,17,128,1,128,1,136,3,0,1,128,0,192,3,0,1,128,0,192,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,248,0,0,0,0,7,254,0,0,0,0,7,7,128,0,0,0,3,129,192,7,248,0,0,224,192,15,240,0,0,112,96,28,112,63,252,56,96,56,225,255,255,142,48,112,195,192,3,199,48,97,143,0,0,243,176,195,156,0,0,56,240,199,56,1,128,28,112,198,96,1,128,6,48,204,224,1,128,7,0,221,192,1,128,3,128,249,128,1,128,1,128,115,0,1,128,0,192,99,0,1,128,0,192,38,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,1,128,28,236,62,96,1,128,6,124,60,224,1,128,7,60,57,192,1,128,3,156,17,128,1,128,1,136,3,0,1,128,0,192,3,0,1,128,0,192,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,31,0,0,0,0,0,127,224,0,0,0,1,224,224,0,0,0,3,129,192,0,0,0,7,7,0,0,31,224,6,14,0,0,15,240,6,28,63,252,14,56,12,113,254,127,135,28,12,227,192,3,195,14,13,207,0,0,241,134,15,28,0,0,56,195,14,56,1,128,28,227,12,96,1,128,6,99,0,224,1,128,7,51,1,192,1,128,3,155,1,128,1,128,1,159,3,0,1,128,0,206,3,0,1,128,0,198,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,206,0,0,115,0,1,135,128,1,225,128,3,1,240,15,128,192,6,0,127,254,0,96,4,0,7,224,0,32,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,1,128,28,236,62,96,1,128,6,124,60,224,1,128,7,60,57,192,1,128,3,156,17,128,1,128,1,136,3,0,1,128,0,192,3,0,1,128,0,192,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,248,0,0,0,0,7,254,0,0,0,0,7,7,128,0,0,0,3,129,192,7,248,0,0,224,192,15,240,0,0,112,96,28,112,63,252,56,96,56,225,255,255,142,48,112,195,192,3,199,48,97,143,0,0,243,176,195,156,0,0,56,240,199,56,1,128,28,112,198,96,1,128,6,48,204,224,1,128,7,0,221,192,1,128,3,128,249,128,1,128,1,128,115,0,1,128,0,192,99,0,1,128,0,192,38,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,1,128,28,236,62,96,1,128,6,124,60,224,1,128,7,60,57,192,1,128,3,156,17,128,1,128,1,136,3,0,1,128,0,192,3,0,1,128,0,192,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,31,0,0,0,0,0,127,224,0,0,0,1,224,224,0,0,0,3,129,192,0,0,0,7,7,0,0,31,224,6,14,0,0,15,240,6,28,63,252,14,56,12,113,254,127,135,28,12,227,192,3,195,14,13,207,0,0,241,134,15,28,0,0,56,195,14,56,1,128,28,227,12,96,1,128,6,99,0,224,1,128,7,51,1,192,1,128,3,155,1,128,1,128,1,159,3,0,1,128,0,206,3,0,1,128,0,198,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,206,0,0,115,0,1,135,128,1,225,128,3,1,240,15,128,192,6,0,127,254,0,96,4,0,7,224,0,32,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,1,128,28,236,62,96,1,128,6,124,60,224,1,128,7,60,57,192,1,128,3,156,17,128,1,128,1,136,3,0,1,128,0,192,3,0,1,128,0,192,6,0,1,128,0,96,6,0,1,128,0,96,6,0,1,128,0,96,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,248,0,0,0,0,7,254,0,0,0,0,7,7,128,0,0,0,3,129,192,7,248,0,0,224,192,15,240,0,0,112,96,28,112,63,252,56,96,56,225,255,255,142,48,112,195,192,3,199,48,97,143,0,0,243,176,195,156,0,0,56,240,199,56,0,64,28,112,198,96,0,96,6,48,204,224,0,192,7,0,221,192,0,192,3,128,249,128,0,192,1,128,115,0,0,192,0,192,99,0,0,192,0,192,38,0,0,192,0,96,6,0,0,192,0,96,6,0,0,192,0,96,12,0,0,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,0,1,128,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,254,0,0,127,128,3,255,0,0,255,192,7,14,0,0,112,224,12,28,0,0,56,48,24,56,63,252,28,24,24,113,255,255,142,24,48,227,192,3,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,96,0,4,6,124,60,224,0,12,7,60,57,192,0,12,3,156,17,128,0,12,1,136,3,0,0,24,0,192,3,0,0,24,0,192,6,0,0,48,0,96,6,0,0,48,0,96,6,0,0,96,0,96,12,0,0,96,0,48,12,0,0,192,0,48,12,0,0,192,0,48,12,0,1,192,0,48,12,1,255,128,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,238,0,0,119,0,1,199,128,1,227,128,3,129,240,15,129,192,7,0,127,254,0,224,6,0,15,240,0,96,0,0,0,0,0,0},
  {0,31,0,0,0,0,0,127,224,0,0,0,1,224,224,0,0,0,3,129,192,0,0,0,7,7,0,0,31,224,6,14,0,0,15,240,6,28,63,252,14,56,12,113,254,127,135,28,12,227,192,3,195,14,13,207,0,0,241,134,15,28,0,0,56,195,14,56,0,0,28,227,12,96,0,0,6,99,0,224,0,0,7,51,1,192,0,0,3,155,1,128,0,0,1,159,3,0,0,0,96,206,3,0,0,0,224,198,6,0,0,1,192,96,6,0,0,3,128,96,6,0,0,6,0,96,12,0,0,28,0,48,12,0,0,56,0,48,12,0,0,112,0,48,12,0,0,224,0,48,12,1,255,192,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,206,0,0,115,0,1,135,128,1,225,128,3,1,240,15,128,192,6,0,127,254,0,96,4,0,7,224,0,32,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,127,128,0,0,0,1,255,192,0,0,0,3,131,128,0,63,128,7,7,0,0,63,224,14,30,0,0,28,112,12,56,63,252,14,56,12,113,254,127,134,28,24,227,192,3,195,14,25,207,0,0,241,134,31,156,0,0,57,198,30,56,0,0,28,230,12,96,0,0,6,118,8,192,0,0,3,54,1,192,0,0,3,158,1,128,0,0,1,142,3,0,0,0,0,204,3,0,0,0,0,196,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,12,0,0,0,0,48,12,0,0,0,12,48,12,0,0,3,252,48,12,0,0,255,240,48,12,1,255,252,0,48,12,0,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,14,0,0,0,0,112,6,0,0,0,0,96,6,0,0,0,0,96,7,0,0,0,0,224,3,0,0,0,0,192,1,128,0,0,1,128,1,128,0,0,1,128,0,192,0,0,3,0,0,96,0,0,6,0,0,112,0,0,14,0,0,120,0,0,30,0,0,206,0,0,115,0,1,135,128,1,225,128,3,1,240,15,128,192,6,0,127,254,0,96,4,0,7,224,0,32,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,128,0,0,1,136,3,0,0,0,0,192,3,0,0,0,0,192,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,1,255,128,0,48,12,1,255,240,0,48,12,0,0,124,0,48,12,0,0,31,0,48,12,0,0,3,192,48,12,0,0,0,240,48,6,0,0,0,56,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,128,0,0,1,136,3,0,0,0,0,192,3,0,0,0,0,192,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,0,192,0,48,12,0,0,192,0,48,12,0,0,96,0,48,12,0,0,96,0,48,6,0,0,48,0,96,6,0,0,56,0,96,6,0,0,24,0,96,3,0,0,28,0,192,3,128,0,12,1,192,1,128,0,14,1,128,0,192,0,6,3,0,0,224,0,6,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,128,0,0,1,136,3,0,0,0,0,192,3,0,0,0,0,192,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,1,128,0,48,12,0,3,0,0,48,12,0,3,0,0,48,12,0,3,0,0,48,6,0,3,0,0,96,6,0,6,0,0,96,6,0,6,0,0,96,3,0,6,0,0,192,3,128,6,0,1,192,1,128,6,0,1,128,0,192,12,0,3,0,0,224,12,0,7,0,0,112,12,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,128,0,0,1,136,3,0,0,0,0,192,3,0,0,0,0,192,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,1,255,128,0,48,12,1,255,128,0,48,12,0,14,0,0,48,12,0,28,0,0,48,12,0,120,0,0,48,12,0,224,0,0,48,6,3,192,0,0,96,6,7,0,0,0,96,6,14,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,254,0,0,127,0,3,255,0,0,255,192,7,14,0,0,112,224,14,28,0,0,56,112,28,56,31,248,28,56,24,112,255,255,14,24,48,227,224,7,199,12,49,207,0,0,243,140,51,156,0,0,57,204,55,56,0,0,28,236,62,112,0,0,14,124,60,224,0,0,7,60,57,192,0,0,3,156,17,128,0,0,1,136,3,0,0,0,0,192,3,0,0,0,0,192,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,12,0,0,0,0,48,12,0,0,0,0,48,12,48,0,0,0,48,12,63,248,0,0,48,12,7,255,128,0,48,12,1,255,128,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,12,0,0,0,0,48,6,0,0,0,0,96,6,0,0,0,0,96,6,0,0,0,0,96,3,0,0,0,0,192,3,128,0,0,1,192,1,128,0,0,1,128,0,192,0,0,3,0,0,224,0,0,7,0,0,112,0,0,14,0,0,120,0,0,30,0,0,254,0,0,127,0,1,199,0,0,227,128,3,131,224,7,193,192,7,0,255,255,0,224,6,0,31,248,0,96,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Birthday cake animation (32x32, 27 frames)
const byte PROGMEM cake_anim_frames[][128] = {
  {0,0,0,0,0,0,0,0,0,1,128,0,0,3,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,128,0,0,3,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,128,0,0,3,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,128,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,2,5,160,0,0,7,192,0,0,1,128,0,2,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,2,5,160,0,9,7,192,0,0,1,128,0,2,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,2,4,32,0,2,5,160,0,9,135,224,0,9,129,128,0,2,3,192,0,2,7,224,0,0,4,32,0,2,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,2,4,32,0,2,5,160,0,9,135,224,0,8,129,128,0,2,3,192,0,2,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,2,4,32,0,2,5,160,0,24,135,224,0,24,129,128,0,2,3,192,0,2,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,2,4,32,0,0,5,160,0,0,7,224,0,0,1,128,0,0,3,192,0,2,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,0,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,128,0,0,1,192,0,0,3,64,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,128,0,0,1,192,0,0,2,64,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,128,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,0,0,1,128,0,0,3,192,32,0,7,224,64,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,64,0,1,128,64,0,3,193,176,0,7,224,64,0,4,32,64,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,64,0,1,128,64,0,3,193,176,0,7,224,64,0,4,32,64,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,64,0,1,128,0,0,3,193,176,0,7,224,64,0,4,32,64,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,64,0,1,128,0,0,3,193,16,0,7,224,0,0,4,32,64,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,7,224,64,0,1,128,0,0,3,193,16,0,7,224,0,0,4,32,64,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,3,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,224,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,1,128,0,0,2,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,1,128,0,0,3,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0},
  {0,0,0,0,0,1,0,0,0,1,128,0,0,3,192,0,0,6,96,0,0,4,32,0,0,4,32,0,0,5,160,0,0,3,192,0,0,1,128,0,0,3,192,0,0,7,224,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,0,4,32,0,7,255,255,224,12,0,0,48,24,0,0,24,24,0,0,24,24,48,12,24,28,206,115,56,31,131,193,248,16,0,0,8,24,0,0,24,127,255,255,254,96,0,0,6,63,255,255,252,31,255,255,248,0,0,0,0}
};

bool isBirthdayTime() {
  time_t nowTime; time(&nowTime);
  struct tm t; localtime_r(&nowTime, &t);
  // Returns true only on the exact date, within the 1-minute window
  return (t.tm_mon + 1 == BDAY_MONTH) &&
         (t.tm_mday   == BDAY_DAY)    &&
         (t.tm_hour   == BDAY_HOUR)   &&
         (t.tm_min    == BDAY_MINUTE);
}

// Checks if we are in the 10 seconds right before the birthday starts
bool isAlarmTime() {
  time_t nowTime; time(&nowTime);
  time_t alarmTime = nowTime + 10;
  struct tm t; localtime_r(&alarmTime, &t);
  return !isBirthdayTime() &&
         (t.tm_mon + 1 == BDAY_MONTH) &&
         (t.tm_mday   == BDAY_DAY)    &&
         (t.tm_hour   == BDAY_HOUR)   &&
         (t.tm_min    == BDAY_MINUTE);
}

void drawBirthdayAnimation() {
  static unsigned long lastBdayFrame = 0;
  static int           bdayFrame     = 0;
  unsigned long        now           = millis();

  // Animate at the correct frame rate (approx. every 42 ms)
  if (now - lastBdayFrame < 42) return;
  lastBdayFrame = now;
  bdayFrame++;

  display.clearDisplay();

  if (isAlarmTime()) {
    // 10 seconds before birthday: Alarm Clock Animation (48x48) centered
    int frameIdx = bdayFrame % 29;
    display.drawBitmap(40, 8, alarm_clock_frames[frameIdx], 48, 48, SSD1306_WHITE);
  } else {
    // Birthday Cake Animation (32x32) centered
    int frameIdx = bdayFrame % 27;
    display.drawBitmap(48, 16, cake_anim_frames[frameIdx], 32, 32, SSD1306_WHITE);

    // --- Scrolling Text banner across the top (Only shown during the cake phase) ---
    const char* msg = "happy birthday archita";
    int msgLen       = strlen(msg) * 6; // font size 1 has 6px spacing per char
    int scrollPeriod = msgLen + SCREEN_WIDTH;
    int xPos         = SCREEN_WIDTH - (bdayFrame * 2) % scrollPeriod;
    if (xPos < -msgLen) xPos = SCREEN_WIDTH;

    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    
    // CRITICAL FIX: Turn off text wrap so the text doesn't flow down to the middle/sticky line!
    display.setTextWrap(false);
    
    display.setCursor(xPos, 0); // scroll along Y=0 (top edge)
    display.print(msg);
  }

  display.display();
}

void updateLeds() {
  static unsigned long lastLedsUpdate = 0;
  static bool ledState = false; 
  static bool lastSwitchState = HIGH; 
  
  bool currentSwitchState = 0;
  
  if (currentSwitchState == LOW) { // Switch ON (connected to GND)
    unsigned long now = millis();
    
    switch (currentLedMode) {
      case 1: // Only First LED ON
        digitalWrite(LED1_PIN, HIGH);
        digitalWrite(LED2_PIN, LOW);
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 5000)) {
          lastLedsUpdate = now;
          Serial.println("LED State: Only LED1 (D26) is ON");
        }
        break;
        
      case 2: // Only Second LED ON
        digitalWrite(LED1_PIN, LOW);
        digitalWrite(LED2_PIN, HIGH);
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 5000)) {
          lastLedsUpdate = now;
          Serial.println("LED State: Only LED2 (D27) is ON");
        }
        break;
        
      case 3: // Both LEDs ON
        digitalWrite(LED1_PIN, HIGH);
        digitalWrite(LED2_PIN, HIGH);
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 5000)) {
          lastLedsUpdate = now;
          Serial.println("LED State: Both LEDs are ON");
        }
        break;
        
      case 4: // Alternating Blink (one by one)
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 500)) {
          lastLedsUpdate = now;
          ledState = !ledState;
          if (ledState) {
            digitalWrite(LED1_PIN, HIGH);
            digitalWrite(LED2_PIN, LOW);
            Serial.println("LED Blink: LED1 (D26) is ON, LED2 (D27) is OFF");
          } else {
            digitalWrite(LED1_PIN, LOW);
            digitalWrite(LED2_PIN, HIGH);
            Serial.println("LED Blink: LED1 (D26) is OFF, LED2 (D27) is ON");
          }
        }
        break;
        
      case 5: // Blink First LED
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 500)) {
          lastLedsUpdate = now;
          ledState = !ledState;
          digitalWrite(LED1_PIN, ledState ? HIGH : LOW);
          digitalWrite(LED2_PIN, LOW);
          Serial.print("LED Blink: LED1 (D26) is ");
          Serial.println(ledState ? "ON" : "OFF");
        }
        break;
        
      case 6: // Blink Second LED
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 500)) {
          lastLedsUpdate = now;
          ledState = !ledState;
          digitalWrite(LED1_PIN, LOW);
          digitalWrite(LED2_PIN, ledState ? HIGH : LOW);
          Serial.print("LED Blink: LED2 (D27) is ");
          Serial.println(ledState ? "ON" : "OFF");
        }
        break;
        
      case 0: // All OFF
      default:
        digitalWrite(LED1_PIN, LOW);
        digitalWrite(LED2_PIN, LOW);
        if (lastSwitchState == HIGH || (now - lastLedsUpdate >= 5000)) {
          lastLedsUpdate = now;
          Serial.println("LED State: All LEDs are OFF");
        }
        break;
    }
  } else { // Switch OFF
    digitalWrite(LED1_PIN, LOW);
    digitalWrite(LED2_PIN, LOW);
    if (lastSwitchState == LOW) {
      Serial.println("Switch OFF: Both LEDs turned OFF");
    }
  }
  lastSwitchState = currentSwitchState;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(TOUCH_PIN, INPUT_PULLDOWN);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(SWITCH_PIN, INPUT_PULLUP);
  Wire.begin(SDA_PIN, SCL_PIN);
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println("SSD1306 allocation failed");
    while(true);
  }
  
  // Initialize RoboEyes Library Parameters
  roboEyes.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 100); 
  roboEyes.setAutoblinker(ON, 3, 2); 
  roboEyes.setIdleMode(ON, 2, 2); 
  roboEyes.setWidth(36, 36); 
  roboEyes.setHeight(36, 36); 
  roboEyes.setBorderradius(8, 8); 
  roboEyes.setSpacebetween(10); 
  
  display.dim(false); 
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setFont(NULL);
  display.setCursor(10, 25);
  display.print("System Starting...");
  display.display();
  delay(1000);

  loadConfig();
  startConfigPortal();



  playBootAnimation();

  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 8000)) { delay(250); }
  
  configTime(0, 0, ntpServer);
  setenv("TZ", tzString.c_str(), 1); 
  tzset();

  if (WiFi.status() == WL_CONNECTED) {
    getWeatherAndForecast();
  }
  lastWeatherUpdate = lastPageSwitch = millis();
}

void loop() {
  updateLeds();
  configServer.handleClient();
  dnsServer.processNextRequest(); 
  
  unsigned long now = millis();

  switch (currentMode) {
    case MODE_DESKBUDDY_MAIN: {
      handleTouch();
      
      if (now - lastWeatherUpdate > 600000) { 
        getWeatherAndForecast(); 
        lastWeatherUpdate = now; 
      }
      
      // Use a longer hold time when the expression (face) page is displayed
      unsigned long pageHold = (currentPage == 0) ? EMO_PAGE_INTERVAL : PAGE_INTERVAL;
      if (currentPage < 3 && now - lastPageSwitch > pageHold) { 
        currentPage++; 
        if (currentPage > 2) currentPage = 0; 
        lastPageSwitch = now; 
      }

      // --- BIRTHDAY CHECK: override everything for 10s alarm + 1 minute cake animation ---
      if (isBirthdayTime() || isAlarmTime()) {
        drawBirthdayAnimation();
        break;  // Skip all other pages during this time
      }

      display.clearDisplay();
      
      switch (currentPage) {
        case 0: drawEmoPage(); break; // Handled dynamically by RoboEyes setup now
        case 1: drawClock(); break; 
        case 2: drawWeatherCard(); break;
        case 3: drawWorldClock(); break;
        case 4: drawForecastPage(); break;
      }
      display.display();
      break;
    }

    case MODE_CANVAS:
    case MODE_TEXT_DISPLAY:
      if (now - lastWeatherUpdate > 600000) { 
        getWeatherAndForecast(); 
        lastWeatherUpdate = now; 
      }
      
      lastPageSwitch = now; 

      if (screenNeedsUpdate && (now - lastDisplayUpdate > 50)) {
        display.display();
        lastDisplayUpdate = now;
        screenNeedsUpdate = false;
      }
      break;

// (Flappy Bird loop case removed)

    case MODE_DINO_GAME:
      // Run game at ~30fps
      if (now - lastDinoFrame > 33) {
        lastDinoFrame = now;
        lastPageSwitch = now;

        // Touch to start
        if (!dinoStarted && !dinoGameOver) {
          bool t = digitalRead(TOUCH_PIN);
          if (t && !lastDinoTouchState) {
            dinoStarted = true;
            dinoVelY = -6.5;
          }
          lastDinoTouchState = t;
          drawDinoGame();
          break;
        }

        // Touch to restart after game over
        if (dinoGameOver) {
          bool t = digitalRead(TOUCH_PIN);
          if (t && !lastDinoTouchState) {
            resetDinoGame();
            dinoStarted = true;
          }
          lastDinoTouchState = t;
          drawDinoGame();
          break;
        }

        updateDinoGame();
        drawDinoGame();
      }
      break;

    case MODE_MEDIA:
      // Keep the web server happy; display is updated by handleUploadFrame()
      lastPageSwitch = now;
      break;
  }
}
