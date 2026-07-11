#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// ============== DEFAULT PIN DEFINITIONS ==============
#define PIR_PIN       14

// ============== CONFIGURATION ==============
// Access Point credentials (local hotspot)
const char* ap_ssid = "SmartClass_AP";
const char* ap_password = "12345678";

// Station credentials (external WiFi for internet)
const char* sta_ssid = "Vighnesh";
const char* sta_password = "11111112";

// MongoDB API endpoint
const char* apiEndpoint = "https://esp-2-om6t.onrender.com/api/energy";

const float COST_PER_KWH = 5.0;

WebServer server(80);

// ============== APPLIANCE STRUCTURE ==============
#define MAX_APPLIANCES 6

struct Appliance {
    bool active;
    String name;
    int pin;
    float watts;
    bool state;
    float onSeconds;
};

Appliance appliances[MAX_APPLIANCES];
int applianceCount = 0;

// ============== STATE VARIABLES ==============
bool pirDetected    = false;
bool autoMode       = true;
bool roomOccupied   = false;

// ============== NETWORK STATE ==============
bool staConnected     = false;
bool internetAvailable = false;
unsigned long lastSTACheck    = 0;
unsigned long lastInternetCheck = 0;
unsigned long lastDataSync    = 0;
unsigned long lastSyncAttempt = 0;
bool lastSyncSuccess = false;

// ============== WIFI MODE SWITCHING ==============
enum WiFiSyncState {
    SYNC_IDLE,          // AP mode, serving dashboard
    SYNC_CONNECTING,    // Switched to STA, waiting for connection
    SYNC_SENDING,       // Connected, sending data
    SYNC_DONE           // Done, switching back to AP
};

WiFiSyncState syncState = SYNC_IDLE;
unsigned long syncStateStart = 0;
const unsigned long STA_CONNECT_TIMEOUT = 15000;  // 15s to connect
const unsigned long SYNC_TOTAL_TIMEOUT  = 30000;  // 30s max for entire sync cycle
int connectedClients = 0;

const unsigned long STA_CHECK_INTERVAL     = 5000;
const unsigned long INTERNET_CHECK_INTERVAL = 15000;
const unsigned long DATA_SYNC_INTERVAL     = 30000;   // Sync every 30s for testing
const unsigned long SYNC_RETRY_INTERVAL    = 30000;

// ============== TIMING ==============
unsigned long lastPIRTrigger = 0;
unsigned long lastPowerCalc  = 0;
unsigned long bootTime       = 0;

long vacantDelay   = 30000;
const long powerInterval = 1000;

// ============== EVENT LOG ==============
#define MAX_LOG_ENTRIES 20
String eventLog[MAX_LOG_ENTRIES];
int logIndex = 0;
int logCount = 0;

void addLog(String msg) {
    unsigned long sec = (millis() - bootTime) / 1000;
    int h = sec / 3600;
    int m = (sec % 3600) / 60;
    int s = sec % 60;
    char timeBuf[12];
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d:%02d", h, m, s);
    eventLog[logIndex] = String(timeBuf) + " - " + msg;
    logIndex = (logIndex + 1) % MAX_LOG_ENTRIES;
    if (logCount < MAX_LOG_ENTRIES) logCount++;
}

// ============== SENSOR FUNCTIONS ==============

// ============== APPLIANCE FUNCTIONS ==============

void initAppliancePin(int idx) {
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) return;
    pinMode(appliances[idx].pin, OUTPUT);
    // Relay module: HIGH = OFF (active LOW relay)
    digitalWrite(appliances[idx].pin, HIGH);
    appliances[idx].state = false;
}

void setAppliance(int idx, bool state) {
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) return;
    if (appliances[idx].state != state) {
        addLog(appliances[idx].name + (state ? " turned ON" : " turned OFF"));
    }
    appliances[idx].state = state;
    // Active LOW relay: ON=LOW, OFF=HIGH
    int pinVal = state ? LOW : HIGH;
    digitalWrite(appliances[idx].pin, pinVal);
    Serial.println("[DEBUG] setAppliance idx=" + String(idx) + " name=" + appliances[idx].name + " pin=" + String(appliances[idx].pin) + " -> " + (pinVal == LOW ? "LOW" : "HIGH"));
    Serial.println("[DEBUG] digitalRead pin " + String(appliances[idx].pin) + " = " + String(digitalRead(appliances[idx].pin)));
}

bool isReservedPin(int pin) {
    int reserved[] = {PIR_PIN, 0, 1, 3, 6, 7, 8, 9, 10, 11, 34, 35, 36, 39};
    int resCount = sizeof(reserved) / sizeof(reserved[0]);
    for (int i = 0; i < resCount; i++) {
        if (pin == reserved[i]) return true;
    }
    return false;
}

bool isPinInUse(int pin, int excludeIdx) {
    for (int i = 0; i < MAX_APPLIANCES; i++) {
        if (i == excludeIdx) continue;
        if (appliances[i].active && appliances[i].pin == pin) return true;
    }
    return false;
}

int addAppliance(String name, int pin, float watts) {
    int slot = -1;
    for (int i = 0; i < MAX_APPLIANCES; i++) {
        if (!appliances[i].active) {
            slot = i;
            break;
        }
    }
    if (slot == -1) return -1;

    for (int i = 0; i < MAX_APPLIANCES; i++) {
        if (appliances[i].active && appliances[i].pin == pin) {
            return -2;
        }
    }

    appliances[slot].active = true;
    appliances[slot].name = name;
    appliances[slot].pin = pin;
    appliances[slot].watts = watts;
    appliances[slot].state = false;
    appliances[slot].onSeconds = 0;

    initAppliancePin(slot);
    applianceCount++;

    addLog("Added: " + name + " on GPIO" + String(pin) + " (" + String(watts, 0) + "W)");
    return slot;
}

bool removeAppliance(int idx) {
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) return false;

    setAppliance(idx, false);
    pinMode(appliances[idx].pin, INPUT);

    addLog("Removed: " + appliances[idx].name);

    appliances[idx].active = false;
    appliances[idx].name = "";
    appliances[idx].pin = -1;
    appliances[idx].watts = 0;
    appliances[idx].state = false;
    appliances[idx].onSeconds = 0;
    applianceCount--;

    return true;
}

// ============== NETWORK FUNCTIONS ==============

// Switch to AP mode (dashboard serving)
void switchToAPMode() {
    Serial.println("\n[WIFI] Switching to AP mode...");
    WiFi.disconnect(true);
    delay(200);
    WiFi.mode(WIFI_OFF);
    delay(200);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ap_ssid, ap_password);
    delay(500);
    staConnected = false;
    internetAvailable = false;
    syncState = SYNC_IDLE;
    Serial.println("[WIFI] AP mode active: " + WiFi.softAPIP().toString());
    Serial.println("[WIFI] Dashboard: http://" + WiFi.softAPIP().toString());
}

// Start STA connection for sync - uses PURE STA mode for reliable hotspot connection
void startSTASync() {
    syncState = SYNC_CONNECTING;
    syncStateStart = millis();
    
    Serial.println("\n==============================");
    Serial.println("[SYNC] Starting data sync...");
    Serial.println("[SYNC] Shutting down AP, switching to STA");
    Serial.println("[SYNC] Connecting to: " + String(sta_ssid));
    Serial.println("==============================");
    
    // Pure STA mode - much more reliable for phone hotspot connection
    WiFi.softAPdisconnect(true);
    delay(100);
    WiFi.mode(WIFI_OFF);
    delay(200);
    WiFi.mode(WIFI_STA);
    WiFi.begin(sta_ssid, sta_password);
    
    addLog("Sync: Connecting to " + String(sta_ssid) + "...");
}

// Abort sync and return to AP mode
void abortSync(String reason) {
    addLog("Sync aborted: " + reason);
    Serial.println("[SYNC] ABORTED: " + reason);
    switchToAPMode();
}

void syncDataToMongoDB() {
    float totalWh = 0;
    float currentPower = 0;
    for (int i = 0; i < MAX_APPLIANCES; i++) {
        if (!appliances[i].active) continue;
        totalWh += (appliances[i].onSeconds / 3600.0) * appliances[i].watts;
        if (appliances[i].state) currentPower += appliances[i].watts;
    }
    float cost = (totalWh / 1000.0) * COST_PER_KWH;

    String jsonPayload = "{";
    jsonPayload += "\"occupied\":" + String(roomOccupied ? "true" : "false");
    jsonPayload += ",\"totalWh\":" + String(totalWh, 2);
    jsonPayload += ",\"powerNow\":" + String(currentPower, 1);
    jsonPayload += ",\"cost\":" + String(cost, 2);
    jsonPayload += ",\"timestamp\":" + String(millis() / 1000);
    jsonPayload += ",\"applianceCount\":" + String(applianceCount);
    jsonPayload += ",\"autoMode\":" + String(autoMode ? "true" : "false");

    // Add appliance details
    jsonPayload += ",\"appliances\":[";
    bool first = true;
    for (int i = 0; i < MAX_APPLIANCES; i++) {
        if (!appliances[i].active) continue;
        if (!first) jsonPayload += ",";
        first = false;
        float wh = (appliances[i].onSeconds / 3600.0) * appliances[i].watts;
        jsonPayload += "{\"name\":\"" + appliances[i].name + "\"";
        jsonPayload += ",\"pin\":" + String(appliances[i].pin);
        jsonPayload += ",\"watts\":" + String(appliances[i].watts, 0);
        jsonPayload += ",\"state\":" + String(appliances[i].state ? "true" : "false");
        jsonPayload += ",\"wh\":" + String(wh, 2) + "}";
    }
    jsonPayload += "]";

    // Add event logs to sync
    jsonPayload += ",\"logs\":[";
    for (int i = 0; i < logCount; i++) {
        int idx = (logCount < MAX_LOG_ENTRIES) ? i : (logIndex + i) % MAX_LOG_ENTRIES;
        if (i > 0) jsonPayload += ",";
        String safe = eventLog[idx];
        safe.replace("\"", "'");
        jsonPayload += "\"" + safe + "\"";
    }
    jsonPayload += "]";

    jsonPayload += "}";

    WiFiClientSecure client;
    client.setInsecure(); // Disable SSL certificate verification

    HTTPClient http;
    http.setTimeout(8000); // Increased timeout slightly for SSL handshake
    http.begin(client, apiEndpoint);
    http.addHeader("Content-Type", "application/json");

    int httpCode = http.POST(jsonPayload);
    http.end();

    if (httpCode > 0 && httpCode < 400) {
        addLog("MongoDB sync OK (HTTP " + String(httpCode) + ")");
        lastSyncSuccess = true;
        lastDataSync = millis();
    } else {
        addLog("MongoDB sync failed (HTTP " + String(httpCode) + ")");
        lastSyncSuccess = false;
    }
}

// ============== HTML SENDER (FIXED) ==============

void sendPROGMEMChunk(WiFiClient &client, const char* progmemData, size_t len) {
    const size_t CHUNK = 256;
    char buf[CHUNK];
    size_t sent = 0;
    while (sent < len) {
        size_t toSend = min(CHUNK, len - sent);
        memcpy_P(buf, progmemData + sent, toSend);
        size_t written = client.write((const uint8_t*)buf, toSend);
        if (written == 0) {
            delay(10);
            written = client.write((const uint8_t*)buf, toSend);
            if (written == 0) break;
        }
        sent += written;
        delay(1);
    }
}

// ============== HTML PARTS ==============

const char HTML_PART1[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>Smart Classroom IoT Dashboard</title>
<style>
:root {
  --bg: #033f2d;
  --bg2: #0e2e21;
  --surface: #296f2c;
  --surface-cream: #edf2e3;
  --border: #265734;
  --border-hover: #c8f06a;
  --cyan: #c8f06a;
  --cyan-glow: rgba(200, 240, 106, 0.25);
  --blue: #78c61a;
  --emerald: #78c61a;
  --amber: #f4b400;
  --rose: #f87171;
  --text: #edf2e3;
  --text2: #d7dbd6;
  --text3: #749763;
  --ink: #033f2d;
  --radius-lg: 24px;
  --radius-xl: 32px;
  --radius-md: 16px;
  --radius-sm: 8px;
}
*{margin:0;padding:0;box-sizing:border-box}
@import url('https://fonts.googleapis.com/css2?family=Fraunces:ital,opsz,wght@0,9..144,100..900;1,9..144,100..900&family=Inter:wght@400;500;600;700&display=swap');
body{font-family:'Inter',system-ui,-apple-system,sans-serif;background:var(--bg);color:var(--text);min-height:100vh}
.tp{background:var(--bg2);border-bottom:1px solid var(--border);padding:14px 20px;display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}
.tp h1{font-family:'Fraunces',Georgia,serif;font-size:1.4rem;font-weight:500;color:var(--cyan);display:flex;align-items:center;gap:8px}
.tp h1 span{font-size:1.6rem}
.nb{display:flex;gap:12px;flex-wrap:wrap;align-items:center}
.ni{display:flex;align-items:center;gap:5px;font-size:0.7rem;padding:6px 14px;border-radius:999px;background:var(--bg2);border:1px solid var(--border)}
.net-dot{width:7px;height:7px;border-radius:50%;display:inline-block}
.net-ok{background:var(--cyan)}
.net-err{background:var(--rose)}
.net-warn{background:var(--amber)}
.dot{width:8px;height:8px;border-radius:50%;display:inline-block;margin-right:4px}
.dot-on{background:var(--cyan);animation:pulse 2s infinite}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:0.5}}
.mg{display:flex;align-items:center;background:var(--bg2);border:1px solid var(--border);border-radius:999px;padding:6px 14px;gap:8px;font-size:0.75rem}
.mg label{cursor:pointer;font-weight:500;color:var(--text2)}
.tg{position:relative;width:36px;height:20px}
.tg input{opacity:0;width:0;height:0}
.tg .sl{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:var(--border);border-radius:20px;transition:.3s}
.tg .sl:before{content:'';position:absolute;height:14px;width:14px;left:3px;bottom:3px;background:var(--text2);border-radius:50%;transition:.3s}
.tg input:checked+.sl{background:var(--cyan)}
.tg input:checked+.sl:before{transform:translateX(16px);background:var(--ink)}
.mn{max-width:1200px;margin:0 auto;padding:16px}
.sg{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;margin-bottom:16px}
.si{border:1px solid var(--border);border-radius:var(--radius-lg);padding:18px 16px;text-align:center;transition:all .3s ease;position:relative;overflow:hidden}
.sg .si:nth-child(odd){background:var(--cyan);color:var(--ink)}
.sg .si:nth-child(even){background:var(--surface-cream);color:var(--ink)}
.si:hover{transform:translateY(-2px);border-color:var(--border-hover)}
.si .sv{font-family:'Fraunces',Georgia,serif;font-size:1.8rem;font-weight:500;margin:6px 0 2px;color:var(--ink)}
.si .sl2{font-size:0.7rem;color:var(--ink);opacity:0.7;text-transform:uppercase;letter-spacing:0.8px;font-weight:600}
.si .ic{font-size:1.3rem;margin-bottom:2px}
.occ-present{border-color:var(--blue) !important}
.occ-absent{border-color:var(--text3) !important}
.occ-manual{border-color:var(--ink) !important}
.cd{background:var(--surface);border:1px solid var(--border);border-radius:var(--radius-xl);padding:24px;margin-bottom:16px;transition:border-color 0.3s}
.cd:hover{border-color:var(--border-hover)}
.ct{font-family:'Fraunces',Georgia,serif;font-size:1.15rem;font-weight:500;margin-bottom:14px;color:var(--text);display:flex;align-items:center;justify-content:space-between}
.ab{display:flex;flex-direction:column;gap:6px}
.al{font-size:0.75rem;padding:8px 12px;border-radius:8px;border-left:3px solid}
.ai{background:rgba(200,240,106,0.1);border-color:var(--cyan);color:var(--cyan)}
.aw{background:rgba(244,180,0,0.1);border-color:var(--amber);color:var(--amber)}
.ad{background:rgba(248,113,113,0.1);border-color:var(--rose);color:var(--rose)}
.ak{background:rgba(120,198,26,0.1);border-color:var(--blue);color:var(--blue)}
.rr{display:flex;align-items:center;gap:10px;padding:12px 14px;background:var(--bg2);border:1px solid var(--border);border-radius:var(--radius-md);margin-bottom:8px;flex-wrap:wrap;transition:all .2s}
.rr:hover{border-color:var(--cyan)}
.ri{display:flex;align-items:center;gap:10px;flex:1;min-width:120px}
.ri-i{font-size:1.5rem}
.ri-n{font-weight:600;font-size:0.85rem;color:var(--text)}
.ri-s{font-size:0.7rem;color:var(--text3)}
.rs{font-size:0.7rem;font-weight:700;padding:4px 12px;border-radius:999px;min-width:36px;text-align:center}
.ron{background:var(--cyan);color:var(--ink)}
.rof{background:rgba(116,151,99,0.2);color:var(--text3)}
.bg{display:flex;gap:6px;flex-wrap:wrap;align-items:center}
.bt{border:none;padding:8px 16px;border-radius:999px;cursor:pointer;font-size:0.75rem;font-weight:600;transition:all .2s;font-family:inherit}
.bt:hover{transform:translateY(-1px)}
.bt:active{transform:translateY(0)}
.bn{background:var(--cyan);color:var(--ink)}
.bf{background:rgba(248,113,113,0.15);color:var(--rose);border:1px solid rgba(248,113,113,0.3)}
.bf:hover{background:var(--rose);color:var(--ink)}
.bs{background:var(--surface-cream);color:var(--ink)}
.bt-sm{padding:6px 12px;font-size:0.7rem}
.bt-icon{padding:6px 10px;font-size:0.85rem;background:var(--bg);color:var(--text2);border:1px solid var(--border)}
.bt-icon:hover{border-color:var(--cyan);color:var(--cyan)}
.bt-del:hover{background:rgba(248,113,113,0.15);color:var(--rose);border-color:var(--rose)}
.eg{display:grid;grid-template-columns:repeat(auto-fit,minmax(90px,1fr));gap:8px;margin-top:12px}
.ei{background:var(--bg2);border:1px solid var(--border);border-radius:var(--radius-sm);padding:10px;text-align:center}
.ev{font-family:'Fraunces',Georgia,serif;font-size:1.2rem;font-weight:500;color:var(--cyan)}
.el{font-size:0.65rem;color:var(--text3);margin-top:2px}
.cc{height:180px;position:relative;margin-bottom:8px}
.lb{max-height:200px;overflow-y:auto;font-size:0.72rem;font-family:monospace;color:var(--text2);background:var(--bg2);border:1px solid var(--border);border-radius:var(--radius-sm);padding:10px}
.lb::-webkit-scrollbar{width:4px}
.lb::-webkit-scrollbar-thumb{background:var(--border);border-radius:4px}
.lb div{padding:4px 0;border-bottom:1px solid rgba(38,87,52,0.3)}
.lb div:last-child{border-bottom:none}
.fw{width:100%}
.ft{text-align:center;padding:24px 16px;font-size:0.7rem;color:var(--text3);border-top:1px solid var(--border);margin-top:24px}
.modal-bg{position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(3,63,45,0.7);backdrop-filter:blur(4px);display:none;align-items:center;justify-content:center;z-index:1000;padding:16px}
.modal-bg.show{display:flex}
.modal{background:var(--surface);border:1px solid var(--border);border-radius:var(--radius-lg);padding:24px;width:100%;max-width:440px}
.modal h3{font-family:'Fraunces',Georgia,serif;font-size:1.25rem;font-weight:500;margin-bottom:4px;color:var(--text)}
.modal-sub{font-size:0.75rem;color:var(--text3);margin-bottom:16px}
.modal-btns{display:flex;gap:10px;margin-top:16px;justify-content:flex-end}
.cfg-card{background:var(--bg2);border:1px solid var(--border);border-radius:var(--radius-sm);padding:14px}
.cfg-row{display:flex;align-items:center;gap:10px;margin-bottom:10px}
.cfg-row:last-child{margin-bottom:0}
.cfg-label{font-size:0.78rem;font-weight:600;min-width:55px;color:var(--text3)}
.cfg-select,.cfg-input{flex:1;background:var(--bg);border:1px solid var(--border);color:var(--text);padding:8px 10px;border-radius:var(--radius-sm);font-size:0.78rem;font-family:inherit}
.cfg-select:focus,.cfg-input:focus{outline:none;border-color:var(--cyan)}
.cfg-msg{font-size:0.78rem;padding:8px 12px;border-radius:8px;margin-top:10px;display:none;text-align:center}
.cfg-msg.ok{display:block;background:rgba(120,198,26,0.1);color:var(--blue);border:1px solid rgba(120,198,26,0.2)}
.cfg-msg.err{display:block;background:rgba(248,113,113,0.1);color:var(--rose);border:1px solid rgba(248,113,113,0.2)}
.cfg-msg.ai{display:block;background:rgba(200,240,106,0.1);color:var(--cyan);border:1px solid rgba(200,240,106,0.2)}
.empty-state{text-align:center;padding:30px 20px;color:var(--text3);font-size:0.82rem}
.big-icon{font-size:2.5rem;margin-bottom:8px;opacity:0.5}
.add-btn{background:var(--surface-cream);color:var(--ink);border:none;border-radius:999px;padding:8px 16px;cursor:pointer;font-size:0.78rem;font-weight:600;display:flex;align-items:center;gap:5px;transition:all .2s}
.add-btn:hover{background:var(--cyan);color:var(--ink);transform:translateY(-1px)}
.pir-ctrl{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.pir-ctrl select{background:var(--bg);border:1px solid var(--border);color:var(--text);padding:6px 10px;border-radius:var(--radius-sm);font-size:0.72rem;font-family:inherit;cursor:pointer}
.pir-ctrl select:focus{outline:none;border-color:var(--cyan)}
.pir-status{font-size:0.68rem;color:var(--text3);padding:4px 8px;background:var(--bg2);border-radius:var(--radius-sm)}
.pir-save{border:none;padding:6px 14px;border-radius:999px;cursor:pointer;font-size:0.72rem;font-weight:600;font-family:inherit;background:var(--cyan);color:var(--ink);transition:all .2s;display:inline-flex;align-items:center;gap:4px}
.pir-save:hover{transform:translateY(-1px)}
.pir-save:active{transform:translateY(0)}
.pir-save.saving{background:var(--surface-cream);color:var(--ink);pointer-events:none}
.pir-save.saved{background:var(--blue);color:var(--ink)}
</style>
</head>
<body>
<div class="tp">
<h1><span>🏫</span> Smart Classroom IoT</h1>
<div class="nb">
<div class="ni" id="staStatus"><span class="net-dot net-err"></span><span>WiFi: AP Only</span></div>
<div class="ni" id="inetStatus"><span class="net-dot net-err"></span><span>Internet: --</span></div>
<div class="ni" id="syncStatus"><span class="net-dot net-warn"></span><span>DB: Waiting</span></div>
</div>
<div class="mg">
<span id="sysDot" class="dot dot-on"></span>
<span id="sysLabel" style="font-size:0.72rem;font-weight:500">Online</span>
<div class="tg"><input type="checkbox" id="mg" onchange="tm()" checked><span class="sl"></span></div>
<label for="mg" id="ml"><span style="color:var(--cyan)">● AUTO</span></label>
</div>
</div>

<div class="mn">

<div class="sg">
<div class="si occ-absent" id="occCard">
<div class="ic" id="occIcon">👤</div>
<div class="sv" id="occStatus">--</div>
<div class="sl2" id="occLabel">Occupancy</div>
</div>
<div class="si">
<div class="ic">⚡</div>
<div class="sv" id="pw">0</div>
<div class="sl2">Power W</div>
</div>
<div class="si">
<div class="ic">🔋</div>
<div class="sv" id="te">0</div>
<div class="sl2">Energy Wh</div>
</div>
<div class="si">
<div class="ic">⏱️</div>
<div class="sv" id="up">00:00:00</div>
<div class="sl2">Uptime</div>
</div>
</div>

<div class="cd">
<div class="ct">📡 Alerts</div>
<div class="ab" id="ab"></div>
</div>

<div class="cd">
<div class="ct">
<span>🔌 Appliances (<span id="appCount">0/6</span>)</span>
<button class="add-btn" onclick="openAddModal()">➕ Add</button>
</div>
<div id="appList"><div class="empty-state"><div class="big-icon">📦</div>Loading...</div></div>
</div>

<div class="cd">
<div class="ct">
<span>🔔 Motion Sensor (PIR)</span>
<div class="pir-ctrl">
<span class="pir-status" id="pirDelayCur">Delay: 30s</span>
<select id="pirDelaySelect">
<option value="5000">5s</option>
<option value="10000">10s</option>
<option value="15000">15s</option>
<option value="20000">20s</option>
<option value="30000" selected>30s</option>
<option value="45000">45s</option>
<option value="60000">1 min</option>
<option value="120000">2 min</option>
<option value="180000">3 min</option>
<option value="300000">5 min</option>
<option value="600000">10 min</option>
</select>
<button class="pir-save" id="pirSaveBtn" onclick="setPirDelay()">💾 Save</button>
</div>
</div>
<div style="font-size:0.75rem;color:#94a3b8;margin-bottom:10px">
Time to wait after last motion before marking room as vacant. Longer = fewer false "vacant" triggers.
</div>
<div class="eg" id="pirStats">
<div class="ei"><div class="ev" id="pirState">--</div><div class="el">PIR State</div></div>
<div class="ei"><div class="ev" id="pirOcc">--</div><div class="el">Room Status</div></div>
<div class="ei"><div class="ev" id="pirDelayVal">30s</div><div class="el">Vacant Delay</div></div>
</div>
</div>

)rawliteral";

const char HTML_PART2[] PROGMEM = R"rawliteral(
<div class="cd">
<div class="ct">⚡ Power Usage</div>
<div class="cc" id="chartWrap"><canvas id="pc"></canvas></div>
<div id="noChart" style="display:none;text-align:center;padding:20px;color:#94a3b8;font-size:0.8rem">
📊 Live power chart unavailable (no internet for Chart.js)<br>
<div id="textChart" style="margin-top:12px;text-align:left;font-family:monospace;font-size:0.75rem"></div>
</div>
<div class="eg" id="powerStats"></div>
</div>

<div class="cd fw">
<div class="ct">📋 Event Log</div>
<div class="lb" id="lg">Starting...</div>
</div>

</div>
<div class="ft">Smart Classroom IoT &bull; ESP32 &bull; AP Mode with Auto-Sync</div>

<!-- ADD MODAL -->
<div class="modal-bg" id="addModal">
<div class="modal">
<h3>➕ Add New Appliance</h3>
<div class="modal-sub">Configure a new appliance and assign it to a GPIO pin</div>
<div class="cfg-card">
<div class="cfg-row">
<span class="cfg-label">Type:</span>
<select class="cfg-select" id="add_name">
<option value="Light">💡 Light / Bulb</option>
<option value="Fan">🌀 Fan</option>
<option value="AC">❄️ Air Conditioner</option>
<option value="Projector">📽️ Projector</option>
<option value="Heater">🔥 Heater</option>
<option value="Motor">⚙️ Motor / Pump</option>
<option value="LED Strip">🌈 LED Strip</option>
<option value="Exhaust">🌬️ Exhaust Fan</option>
<option value="Speaker">🔊 Speaker / Amp</option>
<option value="Charger">🔋 Charger Station</option>
<option value="SmartBoard">📺 Smart Board</option>
<option value="CCTV">📹 CCTV Camera</option>
<option value="Custom">🔧 Custom Device</option>
</select>
</div>
<div class="cfg-row">
<span class="cfg-label">GPIO:</span>
<select class="cfg-select" id="add_pin">
<option value="2">GPIO 2</option><option value="4">GPIO 4</option>
<option value="5">GPIO 5</option><option value="12">GPIO 12</option>
<option value="13">GPIO 13</option><option value="15">GPIO 15</option>
<option value="16">GPIO 16</option><option value="17">GPIO 17</option>
<option value="18">GPIO 18</option><option value="19">GPIO 19</option>
<option value="21">GPIO 21</option><option value="22">GPIO 22</option>
<option value="23">GPIO 23</option><option value="25">GPIO 25</option>
<option value="26" selected>GPIO 26</option><option value="27">GPIO 27</option>
</select>
</div>
<div class="cfg-row">
<span class="cfg-label">Watts:</span>
<input type="number" class="cfg-input" id="add_watts" value="40" min="1" max="5000" step="1">
<span style="font-size:0.75rem;color:#94a3b8">W</span>
</div>
</div>
<div class="cfg-msg" id="addMsg"></div>
<div class="modal-btns">
<button class="bt bf" onclick="closeAddModal()">✕ Cancel</button>
<button class="bt bn" onclick="doAdd()">➕ Add</button>
</div>
</div>
</div>

<!-- EDIT MODAL -->
<div class="modal-bg" id="editModal">
<div class="modal">
<h3>⚙️ Configure Appliance</h3>
<div class="modal-sub" id="editSub">Edit appliance settings</div>
<input type="hidden" id="edit_idx">
<div class="cfg-card">
<div class="cfg-row">
<span class="cfg-label">Type:</span>
<select class="cfg-select" id="edit_name">
<option value="Light">💡 Light / Bulb</option>
<option value="Fan">🌀 Fan</option>
<option value="AC">❄️ Air Conditioner</option>
<option value="Projector">📽️ Projector</option>
<option value="Heater">🔥 Heater</option>
<option value="Motor">⚙️ Motor / Pump</option>
<option value="LED Strip">🌈 LED Strip</option>
<option value="Exhaust">🌬️ Exhaust Fan</option>
<option value="Speaker">🔊 Speaker / Amp</option>
<option value="Charger">🔋 Charger Station</option>
<option value="SmartBoard">📺 Smart Board</option>
<option value="CCTV">📹 CCTV Camera</option>
<option value="Custom">🔧 Custom Device</option>
</select>
</div>
<div class="cfg-row">
<span class="cfg-label">GPIO:</span>
<select class="cfg-select" id="edit_pin">
<option value="2">GPIO 2</option><option value="4">GPIO 4</option>
<option value="5">GPIO 5</option><option value="12">GPIO 12</option>
<option value="13">GPIO 13</option><option value="15">GPIO 15</option>
<option value="16">GPIO 16</option><option value="17">GPIO 17</option>
<option value="18">GPIO 18</option><option value="19">GPIO 19</option>
<option value="21">GPIO 21</option><option value="22">GPIO 22</option>
<option value="23">GPIO 23</option><option value="25">GPIO 25</option>
<option value="26">GPIO 26</option><option value="27">GPIO 27</option>
</select>
</div>
<div class="cfg-row">
<span class="cfg-label">Watts:</span>
<input type="number" class="cfg-input" id="edit_watts" value="40" min="1" max="5000" step="1">
<span style="font-size:0.75rem;color:#94a3b8">W</span>
</div>
</div>
<div class="cfg-msg" id="editMsg"></div>
<div class="modal-btns">
<button class="bt bf" onclick="closeEditModal()">✕ Cancel</button>
<button class="bt bn" onclick="doEdit()">💾 Save</button>
</div>
</div>
</div>

<!-- DELETE CONFIRM MODAL -->
<div class="modal-bg" id="delModal">
<div class="modal" style="max-width:380px">
<h3 style="color:#f87171">🗑️ Remove Appliance</h3>
<div class="modal-sub" id="delSub">Are you sure?</div>
<input type="hidden" id="del_idx">
<div style="background:rgba(239,68,68,0.1);border:1px solid rgba(239,68,68,0.25);
border-radius:10px;padding:14px;text-align:center;margin:12px 0">
<div style="font-size:2rem;margin-bottom:6px" id="delIcon">💡</div>
<div style="font-weight:700;font-size:1rem" id="delName">Light</div>
<div style="font-size:0.75rem;color:#94a3b8;margin-top:4px" id="delInfo">GPIO 26 · 40W</div>
</div>
<div style="font-size:0.78rem;color:#f87171;text-align:center">
⚠️ This will turn off and remove this appliance. Power data will be lost.
</div>
<div class="cfg-msg" id="delMsg"></div>
<div class="modal-btns">
<button class="bt bs" onclick="closeDelModal()">Keep</button>
<button class="bt bf" onclick="doDel()">🗑️ Remove</button>
</div>
</div>
</div>

<script>
var chartJsLoaded=false;
var chartJsScript=document.createElement('script');
chartJsScript.src='https://cdn.jsdelivr.net/npm/chart.js';
chartJsScript.onload=function(){chartJsLoaded=true;initChart();};
chartJsScript.onerror=function(){
    chartJsLoaded=false;
    document.getElementById('chartWrap').style.display='none';
    document.getElementById('noChart').style.display='block';
};
document.head.appendChild(chartJsScript);

var modeChangePending=0;
function setPirDelay(){
    var v=document.getElementById('pirDelaySelect').value;
    var btn=document.getElementById('pirSaveBtn');
    btn.innerHTML='⏳ Saving...';btn.className='pir-save saving';
    fetch('/setpir?delay='+v).then(function(r){return r.json();}).then(function(d){
        if(d.ok){
            document.getElementById('pirDelayCur').innerText='Delay: '+d.label;
            document.getElementById('pirDelayVal').innerText=d.label;
            btn.innerHTML='✅ Saved!';btn.className='pir-save saved';
            setTimeout(function(){btn.innerHTML='💾 Save';btn.className='pir-save';},2000);
        }else{
            btn.innerHTML='❌ Failed';btn.className='pir-save';
            setTimeout(function(){btn.innerHTML='💾 Save';btn.className='pir-save';},2000);
        }
    }).catch(function(){
        btn.innerHTML='❌ Error';btn.className='pir-save';
        setTimeout(function(){btn.innerHTML='💾 Save';btn.className='pir-save';},2000);
    });
}
</script>
<script>
const MP=30;
let lb=[],pd=[];
let ns=0,ps=0;
var pc=null;

const appIcons={
'Light':'💡','Fan':'🌀','AC':'❄️','Projector':'📽️',
'Heater':'🔥','Motor':'⚙️','LED Strip':'🌈','Exhaust':'🌬️',
'Speaker':'🔊','Charger':'🔋','SmartBoard':'📺','CCTV':'📹','Custom':'🔧'
};
const appColors=['rgba(200,240,106,0.7)','rgba(120,198,26,0.7)','rgba(237,242,227,0.7)',
'rgba(116,151,99,0.7)','rgba(38,87,52,0.7)','rgba(49,130,53,0.7)'];

function gi(name){return appIcons[name]||'🔌';}

function initChart(){
    if(!chartJsLoaded)return;
    try{
        var ctx=document.getElementById('pc');
        if(!ctx)return;
        pc=new Chart(ctx,{
            type:'bar',
            data:{labels:lb,datasets:[
                {label:'Total W',data:pd,type:'line',borderColor:'#c8f06a',backgroundColor:'transparent',
                tension:0.4,borderWidth:2,pointRadius:0}
            ]},
            options:{responsive:true,maintainAspectRatio:false,animation:false,
            plugins:{legend:{labels:{color:'#edf2e3',font:{size:10}}}},
            scales:{x:{stacked:true,ticks:{color:'#749763',maxTicksLimit:6,font:{size:8}},
            grid:{color:'rgba(38,87,52,0.15)'}},
            y:{ticks:{color:'#749763',font:{size:9}},grid:{color:'rgba(38,87,52,0.15)'}}}}
        });
        document.getElementById('chartWrap').style.display='block';
        document.getElementById('noChart').style.display='none';
    }catch(e){
        document.getElementById('chartWrap').style.display='none';
        document.getElementById('noChart').style.display='block';
    }
}

function updateTextChart(apps,totalW){
    if(chartJsLoaded&&pc)return;
    var el=document.getElementById('textChart');
    if(!el)return;
    var h='<div style="color:#c8f06a;font-weight:700;margin-bottom:8px">⚡ Total: '+totalW.toFixed(0)+' W</div>';
    if(apps){
        apps.forEach(function(a){
            var pct=totalW>0?Math.round((a.currentW/totalW)*100):0;
            var barW=Math.max(pct,2);
            var color=a.state?'#c8f06a':'#265734';
            h+='<div style="margin:4px 0">';
            h+='<span>'+gi(a.name)+' '+a.name+': '+a.currentW.toFixed(0)+'W </span>';
            h+='<div style="background:#0e2e21;border-radius:4px;height:14px;margin-top:2px;overflow:hidden">';
            h+='<div style="background:'+color+';width:'+barW+'%;height:100%;border-radius:4px;transition:width 0.5s"></div>';
            h+='</div></div>';
        });
    }
    // Show last few readings
    var recent=pd.slice(-8);
    if(recent.length>1){
        h+='<div style="margin-top:10px;color:#749763">Recent: ';
        recent.forEach(function(v,i){
            h+='<span style="color:#c8f06a">'+v.toFixed(0)+'</span>';
            if(i<recent.length-1)h+=' → ';
        });
        h+=' W</div>';
    }
    el.innerHTML=h;
}

function cr(idx,s){
    fetch('/relay?idx='+idx+'&state='+(s?'on':'off')).then(function(r){return r.text();}).then(function(t){
        setTimeout(poll,300);
    });
}

function tm(){
    var a=document.getElementById('mg').checked;
    modeChangePending=Date.now();
    fetch('/mode?auto='+(a?'1':'0')).then(function(){
        modeChangePending=Date.now();
        setTimeout(poll,400);
    }).catch(function(){modeChangePending=0;});
    document.getElementById('ml').innerHTML=a?
        '<span style="color:var(--cyan)">● AUTO</span>':
        '<span style="color:var(--text3)">● MANUAL</span>';
}

function openAddModal(){
    document.getElementById('addModal').classList.add('show');
    document.getElementById('addMsg').className='cfg-msg';
    document.getElementById('addMsg').style.display='none';
}
function closeAddModal(){document.getElementById('addModal').classList.remove('show');}

function doAdd(){
    var n=document.getElementById('add_name').value;
    var p=document.getElementById('add_pin').value;
    var w=document.getElementById('add_watts').value;
    var msg=document.getElementById('addMsg');
    msg.innerText='⏳ Adding...';msg.className='cfg-msg ai';msg.style.display='block';
    fetch('/addapp?name='+encodeURIComponent(n)+'&pin='+p+'&watts='+w)
    .then(function(r){return r.json();}).then(function(d){
        if(d.ok){msg.innerText='✅ '+d.msg;msg.className='cfg-msg ok';
        setTimeout(function(){closeAddModal();poll();},1500);
        }else{msg.innerText='❌ '+d.msg;msg.className='cfg-msg err';}
    }).catch(function(){msg.innerText='❌ Connection failed';msg.className='cfg-msg err';});
}

function openEditModal(idx){
    fetch('/getapp?idx='+idx).then(function(r){return r.json();}).then(function(d){
        if(!d.ok)return;
        document.getElementById('edit_idx').value=idx;
        document.getElementById('edit_name').value=d.name;
        document.getElementById('edit_pin').value=d.pin;
        document.getElementById('edit_watts').value=d.watts;
        document.getElementById('editSub').innerText='Editing: '+gi(d.name)+' '+d.name+' (Slot '+(idx+1)+')';
        document.getElementById('editMsg').className='cfg-msg';
        document.getElementById('editMsg').style.display='none';
        document.getElementById('editModal').classList.add('show');
    });
}
function closeEditModal(){document.getElementById('editModal').classList.remove('show');}

function doEdit(){
    var idx=document.getElementById('edit_idx').value;
    var n=document.getElementById('edit_name').value;
    var p=document.getElementById('edit_pin').value;
    var w=document.getElementById('edit_watts').value;
    var msg=document.getElementById('editMsg');
    msg.innerText='⏳ Saving...';msg.className='cfg-msg ai';msg.style.display='block';
    fetch('/editapp?idx='+idx+'&name='+encodeURIComponent(n)+'&pin='+p+'&watts='+w)
    .then(function(r){return r.json();}).then(function(d){
        if(d.ok){msg.innerText='✅ '+d.msg;msg.className='cfg-msg ok';
        setTimeout(function(){closeEditModal();poll();},1500);
        }else{msg.innerText='❌ '+d.msg;msg.className='cfg-msg err';}
    }).catch(function(){msg.innerText='❌ Connection failed';msg.className='cfg-msg err';});
}

function openDelModal(idx,name,pin,watts){
    document.getElementById('del_idx').value=idx;
    document.getElementById('delIcon').innerText=gi(name);
    document.getElementById('delName').innerText=name;
    document.getElementById('delInfo').innerText='GPIO '+pin+' · '+watts+'W';
    document.getElementById('delSub').innerText='Remove '+name+' from slot '+(idx+1)+'?';
    document.getElementById('delMsg').className='cfg-msg';
    document.getElementById('delMsg').style.display='none';
    document.getElementById('delModal').classList.add('show');
}
function closeDelModal(){document.getElementById('delModal').classList.remove('show');}

function doDel(){
    var idx=document.getElementById('del_idx').value;
    var msg=document.getElementById('delMsg');
    msg.innerText='⏳ Removing...';msg.className='cfg-msg ai';msg.style.display='block';
    fetch('/delapp?idx='+idx).then(function(r){return r.json();}).then(function(d){
        if(d.ok){msg.innerText='✅ '+d.msg;msg.className='cfg-msg ok';
        setTimeout(function(){closeDelModal();poll();},1200);
        }else{msg.innerText='❌ '+d.msg;msg.className='cfg-msg err';}
    }).catch(function(){msg.innerText='❌ Connection failed';msg.className='cfg-msg err';});
}

function buildAppList(apps, isAuto){
    var list=document.getElementById('appList');
    if(!apps||apps.length===0){
        list.innerHTML='<div class="empty-state"><div class="big-icon">📦</div>No appliances configured.<br>Click + to add one.</div>';
        document.getElementById('appCount').innerText='0/6';
        return;
    }
    document.getElementById('appCount').innerText=apps.length+'/6';
    var h='';
    apps.forEach(function(a){
        var icon=gi(a.name);
        var stateText = a.state ? 'ON' : 'OFF';
        var stateClass = a.state ? 'ron' : 'rof';
        
        h+='<div class="rr">';
        h+='<div class="ri"><span class="ri-i">'+icon+'</span><div><div class="ri-n">'+a.name+'</div>';
        h+='<div class="ri-s">GPIO '+a.pin+' · '+a.watts+'W</div></div></div>';
        h+='<span class="rs '+stateClass+'">'+stateText+'</span>';
        h+='<div class="bg">';
        h+='<button class="bt bn bt-sm" onclick="cr('+a.idx+',1)" '+(isAuto?'title="Switch to Manual mode"':'')+'>ON</button>';
        h+='<button class="bt bf bt-sm" onclick="cr('+a.idx+',0)" '+(isAuto?'title="Switch to Manual mode"':'')+'>OFF</button>';
        h+='<button class="bt bt-cfg bt-icon" onclick="openEditModal('+a.idx+')" title="Configure">⚙️</button>';
        h+='<button class="bt bt-del bt-icon" onclick="openDelModal('+a.idx+',\''+a.name.replace(/'/g,"\\'")+'\','+a.pin+','+a.watts+')" title="Delete">🗑️</button>';
        h+='</div></div>';
    });
    list.innerHTML=h;
}

function buildPowerStats(apps,cost){
    var el=document.getElementById('powerStats');
    var h='';
    if(apps){apps.forEach(function(a){
        h+='<div class="ei"><div class="ev">'+a.wh.toFixed(1)+'</div>';
        h+='<div class="el">'+a.name+' Wh</div></div>';
    });}
    h+='<div class="ei"><div class="ev" id="tc">'+cost.toFixed(2)+'</div><div class="el">Cost ₹</div></div>';
    h+='<div class="ei"><div class="ev" id="av">'+(ns>0?(ps/ns).toFixed(0):'0')+'</div><div class="el">Avg W</div></div>';
    el.innerHTML=h;
}

function updateChartDatasets(apps){
    if(!chartJsLoaded||!pc)return;
    var needed=apps?apps.length:0;
    var existingBars=pc.data.datasets.length-1;
    while(existingBars<needed){
        var ci=existingBars%appColors.length;
        pc.data.datasets.splice(existingBars,0,{
            label:'',data:[],backgroundColor:appColors[ci],borderRadius:3,barPercentage:0.5
        });
        existingBars++;
    }
    while(existingBars>needed){
        pc.data.datasets.splice(needed,1);
        existingBars--;
    }
    if(apps){
        apps.forEach(function(a,i){
            pc.data.datasets[i].label=a.name+' W';
            while(pc.data.datasets[i].data.length<lb.length-1)pc.data.datasets[i].data.push(0);
            pc.data.datasets[i].data.push(a.currentW);
        });
    }
}

function updateNetBar(d){
    var staEl=document.getElementById('staStatus');
    if(d.syncState==='connecting'){
        staEl.innerHTML='<span class="net-dot net-warn"></span><span>WiFi: Connecting...</span>';
    }else if(d.syncState==='sending'){
        staEl.innerHTML='<span class="net-dot net-ok"></span><span>WiFi: Syncing Data</span>';
    }else{
        staEl.innerHTML='<span class="net-dot net-err"></span><span>WiFi: AP Only</span>';
    }
    
    var inetEl=document.getElementById('inetStatus');
    if(d.syncState==='sending'){
        inetEl.innerHTML='<span class="net-dot net-ok"></span><span>Internet: Sending</span>';
    }else{
        inetEl.innerHTML='<span class="net-dot net-err"></span><span>Internet: AP Mode</span>';
    }
    
    var syncEl=document.getElementById('syncStatus');
    if(d.syncState==='connecting'){
        syncEl.innerHTML='<span class="net-dot net-warn"></span><span>DB: Connecting...</span>';
    }else if(d.syncState==='sending'){
        syncEl.innerHTML='<span class="net-dot net-warn"></span><span>DB: Sending...</span>';
    }else if(d.lastSyncSuccess){
        syncEl.innerHTML='<span class="net-dot net-ok"></span><span>DB: Last Sync OK</span>';
    }else if(d.lastSyncAttempted){
        syncEl.innerHTML='<span class="net-dot net-err"></span><span>DB: Last Sync Failed</span>';
    }else{
        syncEl.innerHTML='<span class="net-dot net-warn"></span><span>DB: Waiting</span>';
    }
    
    var sysDot=document.getElementById('sysDot');
    var sysLabel=document.getElementById('sysLabel');
    sysDot.className='dot dot-on';
    if(d.syncState!=='idle'){
        sysLabel.innerText='Syncing...';
    }else{
        sysLabel.innerText='Online (AP)';
    }
}

function ga(d){
    var h='';
    
    if(d.autoMode){
        if(d.occupied) h+='<div class="al ai">👤 Room Occupied - Appliances Active</div>';
        else h+='<div class="al aw">🚪 Room Vacant - Appliances Standby</div>';
    }else{
        h+='<div class="al aw">🔧 Manual Mode - Direct Control Active</div>';
    }
    
    h+='<div class="al ak">📶 AP Mode Active (192.168.4.1)</div>';
    
    if(d.syncState==='connecting'){
        h+='<div class="al ai">🔄 Connecting to WiFi for sync...</div>';
    }else if(d.syncState==='sending'){
        h+='<div class="al ai">📤 Sending data to MongoDB...</div>';
    }
    
    if(d.lastSyncSuccess){
        h+='<div class="al ak">🗄️ Last MongoDB sync successful</div>';
    }else if(d.lastSyncAttempted){
        h+='<div class="al ad">🗄️ Last MongoDB sync failed</div>';
    }
    
    if(d.apps){
        var onCount=0;
        d.apps.forEach(function(a){
            if(a.state){
                onCount++;
                h+='<div class="al ai">'+gi(a.name)+' '+a.name+' ON ('+a.watts+'W)</div>';
            }
        });
        if(onCount===0 && d.apps.length>0){
            h+='<div class="al ak">🔋 All appliances OFF - Zero power draw</div>';
        }
    }
    
    if(!d.apps||d.apps.length===0){
        h+='<div class="al aw">📦 No appliances configured</div>';
    }
    
    document.getElementById('ab').innerHTML=h||'<div class="al ak">✅ All systems normal</div>';
}

function fu(s){
    var h=Math.floor(s/3600),m=Math.floor((s%3600)/60),sc=s%60;
    return String(h).padStart(2,'0')+':'+String(m).padStart(2,'0')+':'+String(sc).padStart(2,'0');
}

function poll(){
    fetch('/status').then(function(r){return r.json();}).then(function(d){
        var occCard=document.getElementById('occCard');
        var occStatus=document.getElementById('occStatus');
        var occLabel=document.getElementById('occLabel');
        var occIcon=document.getElementById('occIcon');
        
        if(d.autoMode){
            occLabel.innerText='Occupancy';
            if(d.occupied){
                occStatus.innerText='Present';
                occIcon.innerText='👤';
                occCard.className='si occ-present';
            }else{
                occStatus.innerText='Absent';
                occIcon.innerText='👤';
                occCard.className='si occ-absent';
            }
        }else{
            occLabel.innerText='Control Mode';
            occStatus.innerText='Manual';
            occIcon.innerText='🔧';
            occCard.className='si occ-manual';
        }
        
        document.getElementById('pw').innerText=d.powerNow.toFixed(0);
        document.getElementById('te').innerText=d.totalWh.toFixed(1);
        document.getElementById('up').innerText=fu(d.uptime);

        if(Date.now()-modeChangePending>3000){
            document.getElementById('mg').checked=d.autoMode;
            document.getElementById('ml').innerHTML=d.autoMode?
                '<span style="color:var(--cyan)">● AUTO</span>':
                '<span style="color:var(--text3)">● MANUAL</span>';
        }

        buildAppList(d.apps, d.autoMode);
        ns++;ps+=d.powerNow;
        buildPowerStats(d.apps,d.cost);

        updateNetBar(d);

        // Update PIR sensor stats
        if(typeof d.vacantDelay !== 'undefined'){
            var delSec = d.vacantDelay / 1000;
            var delLabel = delSec >= 60 ? (delSec/60)+'min' : delSec+'s';
            document.getElementById('pirDelayVal').innerText = delLabel;
            document.getElementById('pirDelayCur').innerText = 'Delay: '+delLabel;
            var sel = document.getElementById('pirDelaySelect');
            for(var i=0;i<sel.options.length;i++){
                if(parseInt(sel.options[i].value)===d.vacantDelay){sel.selectedIndex=i;break;}
            }
        }
        document.getElementById('pirState').innerText = d.occupied ? '🟢 Motion' : '⚫ Still';
        document.getElementById('pirOcc').innerText = d.occupied ? 'Occupied' : 'Vacant';

        var t=new Date().toLocaleTimeString();
        if(lb.length>=MP){lb.shift();pd.shift();
            if(pc){
                for(var i=0;i<pc.data.datasets.length-1;i++){
                    if(pc.data.datasets[i].data.length>MP)pc.data.datasets[i].data.shift();
                }
            }
        }
        lb.push(t);pd.push(d.powerNow);

        if(chartJsLoaded&&pc){
            updateChartDatasets(d.apps);
            var lineDs=pc.data.datasets[pc.data.datasets.length-1];
            while(lineDs.data.length>lb.length)lineDs.data.shift();
            pc.update('none');
        }else{
            updateTextChart(d.apps,d.powerNow);
        }

        ga(d);

        if(d.logs&&d.logs.length){
            var lh='';d.logs.forEach(function(l){lh+='<div>'+l+'</div>';});
            document.getElementById('lg').innerHTML=lh;
        }
    }).catch(function(){
        document.getElementById('ab').innerHTML='<div class="al ad">❌ Connection lost to ESP32!</div>';
    });
}

setInterval(poll,2500);
setTimeout(poll,500);
</script>
</body>
</html>
)rawliteral";


// ============== WEB HANDLERS ==============

void handleRoot() {
    WiFiClient client = server.client();

    // Send HTTP headers manually
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html; charset=utf-8");
    client.println("Connection: close");
    client.println("Cache-Control: no-cache");
    client.println();

    // Send PROGMEM HTML using proper PROGMEM-aware function
    
    // Example fix
    sendPROGMEMChunk(client, HTML_PART1, strlen_P(HTML_PART1));
    sendPROGMEMChunk(client, HTML_PART2, strlen_P(HTML_PART2));

    client.flush();
    delay(10);
    client.stop();

    // Tell WebServer we already handled the response
    server.client().stop();
}

void handleStatus() {
    unsigned long uptimeSec = (millis() - bootTime) / 1000;

    float totalWh = 0;
    float currentPower = 0;

    String json = "{";
    json += "\"occupied\":" + String(roomOccupied ? "true" : "false");
    json += ",\"dist\":-1";
    json += ",\"autoMode\":" + String(autoMode ? "true" : "false");
    json += ",\"uptime\":" + String(uptimeSec);

    // Sync state for dashboard
    String syncStateStr = "idle";
    if (syncState == SYNC_CONNECTING) syncStateStr = "connecting";
    else if (syncState == SYNC_SENDING) syncStateStr = "sending";
    else if (syncState == SYNC_DONE) syncStateStr = "done";
    json += ",\"syncState\":\"" + syncStateStr + "\"";
    json += ",\"lastSyncSuccess\":" + String(lastSyncSuccess ? "true" : "false");
    json += ",\"lastSyncAttempted\":" + String((lastSyncAttempt > 0) ? "true" : "false");
    json += ",\"staConnected\":" + String(staConnected ? "true" : "false");
    json += ",\"internetAvailable\":" + String(internetAvailable ? "true" : "false");
    json += ",\"staIP\":\"" + (staConnected ? WiFi.localIP().toString() : String("--")) + "\"";

    // Appliances array
    json += ",\"apps\":[";
    bool first = true;
    for (int i = 0; i < MAX_APPLIANCES; i++) {
        if (!appliances[i].active) continue;
        float wh = (appliances[i].onSeconds / 3600.0) * appliances[i].watts;
        float cw = appliances[i].state ? appliances[i].watts : 0;
        totalWh += wh;
        currentPower += cw;

        if (!first) json += ",";
        first = false;
        json += "{\"idx\":" + String(i);
        json += ",\"name\":\"" + appliances[i].name + "\"";
        json += ",\"pin\":" + String(appliances[i].pin);
        json += ",\"watts\":" + String(appliances[i].watts, 0);
        json += ",\"state\":" + String(appliances[i].state ? "true" : "false");
        json += ",\"wh\":" + String(wh, 2);
        json += ",\"currentW\":" + String(cw, 1);
        json += "}";
    }
    json += "]";

    float cost = (totalWh / 1000.0) * COST_PER_KWH;
    json += ",\"powerNow\":" + String(currentPower, 1);
    json += ",\"totalWh\":" + String(totalWh, 2);
    json += ",\"cost\":" + String(cost, 2);

    json += ",\"logs\":[";
    for (int i = 0; i < logCount; i++) {
        int idx = (logCount < MAX_LOG_ENTRIES) ? i : (logIndex + i) % MAX_LOG_ENTRIES;
        if (i > 0) json += ",";
        String safe = eventLog[idx];
        safe.replace("\"", "'");
        json += "\"" + safe + "\"";
    }
    json += "]";
    json += ",\"vacantDelay\":" + String(vacantDelay);
    json += "}";

    server.send(200, "application/json", json);
}

void handleRelay() {
    int idx = server.arg("idx").toInt();
    Serial.println("[DEBUG] handleRelay: idx=" + String(idx) + " state=" + server.arg("state") + " autoMode=" + String(autoMode));
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) {
        Serial.println("[DEBUG] handleRelay -> INVALID");
        server.send(400, "text/plain", "Invalid");
        return;
    }
    if (autoMode) {
        Serial.println("[DEBUG] handleRelay -> BLOCKED by AUTO mode");
        server.send(200, "text/plain", "AUTO");
        return;
    }
    String stateArg = server.arg("state");
    bool desiredState = (stateArg == "on");
    Serial.println("[DEBUG] handleRelay -> Setting idx=" + String(idx) + " to " + (desiredState ? "ON" : "OFF"));
    setAppliance(idx, desiredState);
    server.send(200, "text/plain", "OK");
}

void handleMode() {
    bool newAutoMode = server.arg("auto") == "1";
    if (autoMode != newAutoMode) {
        autoMode = newAutoMode;
        addLog(autoMode ? "Switched to AUTO mode" : "Switched to MANUAL mode");
    }
    server.send(200, "text/plain", "OK");
}

void handleAddApp() {
    String name = server.arg("name");
    int pin = server.arg("pin").toInt();
    float watts = server.arg("watts").toFloat();

    if (name.length() == 0) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Name required\"}");
        return;
    }
    if (watts <= 0) watts = 40;
    if (applianceCount >= MAX_APPLIANCES) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Maximum " + String(MAX_APPLIANCES) + " appliances reached!\"}");
        return;
    }
    if (isReservedPin(pin)) {
        String reason = "";
        if (pin == PIR_PIN) reason = " (PIR Sensor)";
        else reason = " (System Reserved)";
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"GPIO " + String(pin) + " is reserved" + reason + "!\"}");
        return;
    }
    if (isPinInUse(pin, -1)) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"GPIO " + String(pin) + " already in use by another appliance!\"}");
        return;
    }

    int slot = addAppliance(name, pin, watts);
    if (slot >= 0) {
        server.send(200, "application/json", "{\"ok\":true,\"msg\":\"" + name + " added on GPIO " + String(pin) + " (" + String(watts, 0) + "W)\"}");
    } else {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Failed to add appliance\"}");
    }
}

void handleEditApp() {
    int idx = server.arg("idx").toInt();
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Invalid appliance\"}");
        return;
    }

    String newName = server.arg("name");
    int newPin = server.arg("pin").toInt();
    float newWatts = server.arg("watts").toFloat();

    if (newName.length() == 0) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Name required\"}");
        return;
    }
    if (newWatts <= 0) newWatts = 40;
    if (isReservedPin(newPin)) {
        String reason = "";
        if (newPin == PIR_PIN) reason = " (PIR Sensor)";
        else reason = " (System Reserved)";
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"GPIO " + String(newPin) + " is reserved" + reason + "!\"}");
        return;
    }
    if (isPinInUse(newPin, idx)) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"GPIO " + String(newPin) + " already in use!\"}");
        return;
    }

    setAppliance(idx, false);
    if (appliances[idx].pin != newPin) {
        pinMode(appliances[idx].pin, INPUT);
    }

    appliances[idx].name = newName;
    appliances[idx].pin = newPin;
    appliances[idx].watts = newWatts;

    pinMode(newPin, OUTPUT);
    digitalWrite(newPin, HIGH);

    addLog("Edited: " + newName + " → GPIO" + String(newPin) + " " + String(newWatts, 0) + "W");
    server.send(200, "application/json", "{\"ok\":true,\"msg\":\"" + newName + " updated → GPIO " + String(newPin) + " (" + String(newWatts, 0) + "W)\"}");
}

void handleGetApp() {
    int idx = server.arg("idx").toInt();
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) {
        server.send(200, "application/json", "{\"ok\":false}");
        return;
    }
    String json = "{\"ok\":true";
    json += ",\"name\":\"" + appliances[idx].name + "\"";
    json += ",\"pin\":" + String(appliances[idx].pin);
    json += ",\"watts\":" + String(appliances[idx].watts, 0);
    json += "}";
    server.send(200, "application/json", json);
}

void handleDelApp() {
    int idx = server.arg("idx").toInt();
    if (idx < 0 || idx >= MAX_APPLIANCES || !appliances[idx].active) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Invalid appliance\"}");
        return;
    }
    String name = appliances[idx].name;
    removeAppliance(idx);
    server.send(200, "application/json", "{\"ok\":true,\"msg\":\"" + name + " removed successfully\"}");
}

void handleFavicon() {
    server.send(204, "", "");
}

void handleSetPir() {
    long newDelay = server.arg("delay").toInt();
    if (newDelay < 1000) newDelay = 1000;
    if (newDelay > 600000) newDelay = 600000;
    vacantDelay = newDelay;
    float sec = newDelay / 1000.0;
    String label;
    if (sec >= 60) {
        label = String((int)(sec / 60)) + " min";
    } else {
        label = String((int)sec) + "s";
    }
    addLog("PIR delay set to " + label);
    server.send(200, "application/json", "{\"ok\":true,\"delay\":" + String(newDelay) + ",\"label\":\"" + label + "\"}");
}

void handleNotFound() {
    server.send(404, "text/plain", "Not Found");
}

// ============== SETUP ==============

void setup() {
    Serial.begin(115200);
    bootTime = millis();

    pinMode(PIR_PIN, INPUT);

    // Init all appliance slots as inactive
    for (int i = 0; i < MAX_APPLIANCES; i++) {
        appliances[i].active = false;
        appliances[i].name = "";
        appliances[i].pin = -1;
        appliances[i].watts = 0;
        appliances[i].state = false;
        appliances[i].onSeconds = 0;
    }

    // Add default appliances
    addAppliance("Light", 26, 40.0);
    addAppliance("Fan", 25, 75.0);

    // Start in AP-only mode (dashboard always accessible)
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ap_ssid, ap_password);
    delay(300);

    Serial.println("\n=== Smart Classroom System ===");
    Serial.println("=== AP Mode with Auto-Sync ===");
    Serial.print("AP SSID: ");
    Serial.println(ap_ssid);
    Serial.print("AP Dashboard: http://");
    Serial.println(WiFi.softAPIP());

    // Direct pin test endpoint for debugging
    server.on("/testpin", HTTP_GET, [](){
        int pin = server.arg("pin").toInt();
        int val = server.arg("val").toInt();
        pinMode(pin, OUTPUT);
        digitalWrite(pin, val ? HIGH : LOW);
        int readBack = digitalRead(pin);
        Serial.println("[TEST] GPIO " + String(pin) + " set to " + String(val) + " readback=" + String(readBack));
        server.send(200, "text/plain", "GPIO " + String(pin) + " set to " + String(val) + " (readback=" + String(readBack) + ")");
    });

    server.on("/", HTTP_GET, handleRoot);
    server.on("/status", HTTP_GET, handleStatus);
    server.on("/relay", HTTP_GET, handleRelay);
    server.on("/mode", HTTP_GET, handleMode);
    server.on("/addapp", HTTP_GET, handleAddApp);
    server.on("/editapp", HTTP_GET, handleEditApp);
    server.on("/getapp", HTTP_GET, handleGetApp);
    server.on("/delapp", HTTP_GET, handleDelApp);
    server.on("/setpir", HTTP_GET, handleSetPir);
    server.on("/favicon.ico", HTTP_GET, handleFavicon);
    server.onNotFound(handleNotFound);

    server.begin();
    Serial.println("Web server started on AP!");

    addLog("System booted - AP mode");
    addLog("AP: " + String(ap_ssid));

    lastPowerCalc = millis();
    lastSyncAttempt = 0;
    syncState = SYNC_IDLE;
}

// ============== LOOP ==============

void loop() {
    // Handle web server (always responsive - AP is always on)
    server.handleClient();

    // PIR - Presence Detection
    bool currentPir = digitalRead(PIR_PIN);
    if (currentPir && !pirDetected) {
        addLog("Motion detected (PIR)");
    }
    if (currentPir) lastPIRTrigger = millis();
    pirDetected = currentPir;

    bool wasRecentlyOccupied = (millis() - lastPIRTrigger < vacantDelay);
    bool newOccupied = pirDetected || wasRecentlyOccupied;

    if (roomOccupied && !newOccupied) {
        addLog("Room now vacant");
    } else if (!roomOccupied && newOccupied) {
        addLog("Room now occupied");
    }
    roomOccupied = newOccupied;

    // Serial sensor output
    Serial.printf("[SENSOR] PIR=%d | Occupied=%d | AutoMode=%d\n",
                  pirDetected ? 1 : 0, roomOccupied ? 1 : 0, autoMode ? 1 : 0);

    // Power tracking
    if (millis() - lastPowerCalc >= powerInterval) {
        float elapsed = (millis() - lastPowerCalc) / 1000.0;
        for (int i = 0; i < MAX_APPLIANCES; i++) {
            if (appliances[i].active && appliances[i].state) {
                appliances[i].onSeconds += elapsed;
            }
        }
        lastPowerCalc = millis();
    }

    // Auto control
    if (autoMode) {
        for (int i = 0; i < MAX_APPLIANCES; i++) {
            if (!appliances[i].active) continue;
            setAppliance(i, roomOccupied);
        }
    }

    // ============== WIFI MODE SWITCHING STATE MACHINE ==============
    switch (syncState) {
        case SYNC_IDLE: {
            // Check if it's time to sync
            unsigned long syncInterval = lastSyncSuccess ? DATA_SYNC_INTERVAL : SYNC_RETRY_INTERVAL;
            if (lastSyncAttempt == 0) syncInterval = 60000; // First sync after 15s

            if (millis() - lastSyncAttempt >= syncInterval) {
                // Always sync - AP_STA mode keeps dashboard accessible
                connectedClients = WiFi.softAPgetStationNum();
                Serial.println("Sync starting... (" + String(connectedClients) + " AP clients connected, dashboard stays up)");
                addLog("Sync: Starting (" + String(connectedClients) + " AP clients)");
                startSTASync();
            }
            break;
        }

        case SYNC_CONNECTING: {
            // Print WiFi status every ~1 second
            static unsigned long lastConnPrint = 0;
            if (millis() - lastConnPrint > 1000) {
                lastConnPrint = millis();
                int wifiStatus = WiFi.status();
                String statusStr = "UNKNOWN";
                switch(wifiStatus) {
                    case WL_IDLE_STATUS: statusStr = "IDLE"; break;
                    case WL_NO_SSID_AVAIL: statusStr = "NO_SSID (hotspot not found!)"; break;
                    case WL_CONNECTED: statusStr = "CONNECTED"; break;
                    case WL_CONNECT_FAILED: statusStr = "CONNECT_FAILED (wrong password?)"; break;
                    case WL_DISCONNECTED: statusStr = "DISCONNECTED (trying...)"; break;
                    default: statusStr = "STATUS=" + String(wifiStatus); break;
                }
                unsigned long elapsed = (millis() - syncStateStart) / 1000;
                Serial.println("[SYNC] WiFi: " + statusStr + " (" + String(elapsed) + "s / " + String(STA_CONNECT_TIMEOUT/1000) + "s timeout)");
            }
            
            // Check for timeout
            if (millis() - syncStateStart > STA_CONNECT_TIMEOUT) {
                Serial.println("[SYNC] WiFi status at timeout: " + String(WiFi.status()));
                abortSync("WiFi connect timeout after " + String(STA_CONNECT_TIMEOUT/1000) + "s");
                break;
            }

            // Check if connected
            if (WiFi.status() == WL_CONNECTED) {
                staConnected = true;
                internetAvailable = true;
                Serial.println("\n[SYNC] ✅ CONNECTED to " + String(sta_ssid));
                Serial.println("[SYNC] IP: " + WiFi.localIP().toString());
                Serial.println("[SYNC] RSSI: " + String(WiFi.RSSI()) + " dBm");
                Serial.println("[SYNC] Sending data to: " + String(apiEndpoint));
                addLog("Sync: Connected (" + WiFi.localIP().toString() + " RSSI:" + String(WiFi.RSSI()) + ")");
                syncState = SYNC_SENDING;
                syncStateStart = millis();
            }
            break;
        }

        case SYNC_SENDING: {
            // Check for overall timeout
            if (millis() - syncStateStart > 15000) {
                abortSync("Send timeout");
                break;
            }

            // Send data to MongoDB
            Serial.println("[SYNC] POSTing data to MongoDB via Render...");
            syncDataToMongoDB();
            lastSyncAttempt = millis();

            // Done - switch back to AP
            Serial.println("[SYNC] Data sent, preparing to switch back to AP...");
            syncState = SYNC_DONE;
            syncStateStart = millis();
            break;
        }

        case SYNC_DONE: {
            // Brief delay then switch back to AP
            if (millis() - syncStateStart > 1000) {
                addLog("Sync complete, returning to AP mode");
                Serial.println("[SYNC] ✅ Sync cycle complete!");
                switchToAPMode();

                // Restart web server after mode switch
                server.begin();
                Serial.println("[SYNC] Web server restarted on AP\n");
            }
            break;
        }
    }

    // Small yield to prevent watchdog timer reset
    yield();
    delay(50);
}