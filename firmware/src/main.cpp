// Arci Instruments Fieldline PM3-150 - ESP32-C3 SuperMini + 3x PZEM-004T v3
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_task_wdt.h>
#include <time.h>

#include "config.h"
#include "meter_logic.h"
#include "pzem_frame.h"
#include "web_page.h"

struct Settings {
  String ssid, wpass, id, host, muser, mpass, admin;
  uint16_t port = 1883;
  float ct = DEF_CT;
  Limits lim{DEF_VMIN, DEF_VMAX, DEF_IMAX};
} cfg;

struct Phase {
  bool valid = false;
  float v = 0, i = 0, p = 0, f = 0, pf = 0;  // sudah dikali faktor CT
  EnergyCounter energy;
  PhaseAlarms alarms;
  uint32_t ok = 0, fail = 0;
};

static Phase phases[3];             // dijaga dataLock
static SemaphoreHandle_t dataLock, busLock;
static Preferences prefs;
static WiFiClient net;
static PubSubClient mqtt(net);
static WebServer web(80);
static Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static bool hasOled = false, setupMode = false;
static uint32_t setupSince = 0, restartAt = 0;
static uint8_t page = 0;
static String token;

struct Lock {
  SemaphoreHandle_t s;
  explicit Lock(SemaphoreHandle_t h) : s(h) { xSemaphoreTake(s, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s); }
};

static void snapshot(Phase out[3]) {
  Lock l(dataLock);
  for (int k = 0; k < 3; k++) out[k] = phases[k];
}

// ---------- PZEM ----------
static size_t transact(const uint8_t* req, uint8_t* resp, size_t want) {
  while (Serial1.available()) Serial1.read();
  Serial1.write(req, pzem::REQ_LEN);
  Serial1.flush();
  size_t n = 0;
  const uint32_t t0 = millis();
  while (n < want && millis() - t0 < PZEM_TIMEOUT_MS) {
    if (Serial1.available()) resp[n++] = Serial1.read();
    else delay(1);
    if (n == 5 && (resp[1] & 0x80)) break;  // balasan error hanya 5 byte
  }
  return n;
}

static pzem::Result readPzem(uint8_t addr, pzem::Reading& r) {
  uint8_t q[pzem::REQ_LEN], b[pzem::READ_RESP_LEN];
  pzem::readRequest(addr, q);
  Lock l(busLock);
  pzem::Result res = pzem::Result::Timeout;
  for (int attempt = 0; attempt < 2 && res != pzem::Result::Ok; attempt++)
    res = pzem::parseRead(addr, b, transact(q, b, sizeof b), r);
  return res;
}

static bool setPzemAddress(uint8_t addr) {
  uint8_t q[pzem::REQ_LEN], b[pzem::REQ_LEN];
  pzem::setAddressRequest(pzem::ADDR_ANY, addr, q);
  {
    Lock l(busLock);
    transact(q, b, sizeof b);
    delay(200);
  }
  pzem::Reading r;  // bukti berhasil: modul menjawab di alamat barunya
  return readPzem(addr, r) == pzem::Result::Ok;
}

static void saveEnergy() {
  EnergyCounter e[3];
  {
    Lock l(dataLock);
    for (int k = 0; k < 3; k++) e[k] = phases[k].energy;
  }
  static EnergyCounter saved[3];
  if (!memcmp(e, saved, sizeof e)) return;
  if (prefs.putBytes("energy", e, sizeof e) == sizeof e) memcpy(saved, e, sizeof e);
}

static void pollTask(void*) {
  esp_task_wdt_add(nullptr);
  TickType_t next = xTaskGetTickCount();
  uint32_t lastSave = millis();
  for (;;) {
    for (int k = 0; k < 3; k++) {
      pzem::Reading r;
      const bool ok = readPzem(k + 1, r) == pzem::Result::Ok;
      Lock l(dataLock);
      Phase& p = phases[k];
      if (ok) {
        p.v = r.v; p.f = r.f; p.pf = r.pf;
        p.i = r.i * cfg.ct; p.p = r.p * cfg.ct;
        p.energy.update(r.e_wh, cfg.ct);
        p.valid = true; p.ok++;
        p.alarms.ok(p.v, p.i, cfg.lim, ALARM_AFTER);
      } else {
        p.fail++;
        p.alarms.fail(LOST_AFTER);
        if (p.alarms.lost.on) p.valid = false;
      }
    }
    if (millis() - lastSave > ENERGY_SAVE_MS) { saveEnergy(); lastSave = millis(); }
    esp_task_wdt_reset();
    vTaskDelayUntil(&next, pdMS_TO_TICKS(POLL_MS));
  }
}

// ---------- Pengaturan ----------
static String randomKey(int n) {
  static const char a[] = "abcdefghjkmnpqrstuvwxyz23456789";  // tanpa huruf yang mirip
  String s;
  while (n--) s += a[esp_random() % (sizeof a - 1)];
  return s;
}

static void loadSettings() {
  char mac[5];
  snprintf(mac, sizeof mac, "%04x", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
  cfg.ssid = prefs.getString("ssid", "");
  cfg.wpass = prefs.getString("wpass", "");
  cfg.id = prefs.getString("id", String("panel-") + mac);
  cfg.host = prefs.getString("host", "");
  cfg.port = prefs.getUShort("port", 1883);
  cfg.muser = prefs.getString("muser", "");
  cfg.mpass = prefs.getString("mpass", "");
  cfg.ct = prefs.getFloat("ct", DEF_CT);
  cfg.lim = {prefs.getFloat("vmin", DEF_VMIN), prefs.getFloat("vmax", DEF_VMAX), prefs.getFloat("imax", DEF_IMAX)};
  cfg.admin = prefs.getString("admin", "");
  if (cfg.admin.isEmpty()) {  // password unik per alat, tidak ada password bawaan
    cfg.admin = randomKey(10);
    prefs.putString("admin", cfg.admin);
  }
  EnergyCounter e[3];
  if (prefs.getBytes("energy", e, sizeof e) == sizeof e)
    for (int k = 0; k < 3; k++) phases[k].energy = e[k];
}

// ---------- JSON ----------
static void phaseJson(char* b, size_t n, const Phase& p, long ts) {
  if (p.valid)
    snprintf(b, n, "{\"v\":%.1f,\"i\":%.2f,\"p\":%.0f,\"e\":%.2f,\"f\":%.1f,\"pf\":%.2f,\"alarm\":%u,\"ts\":%ld}", p.v, p.i, p.p, p.energy.kwh, p.f, p.pf, p.alarms.mask(), ts);
  else
    snprintf(b, n, "{\"v\":null,\"i\":null,\"p\":null,\"e\":%.2f,\"f\":null,\"pf\":null,\"alarm\":%u,\"ts\":%ld}", p.energy.kwh, p.alarms.mask(), ts);
}

static void totalJson(char* b, size_t n, const Phase p[3], long ts) {
  float w = 0, va = 0; double e = 0; int c = 0;
  for (int k = 0; k < 3; k++) {
    e += p[k].energy.kwh;
    if (p[k].valid) { w += p[k].p; va += p[k].v * p[k].i; c++; }
  }
  snprintf(b, n, "{\"p\":%.0f,\"e\":%.2f,\"pf\":%.2f,\"phases\":%d,\"ts\":%ld}", w, e, va > 0 ? min(w / va, 1.0f) : 0, c, ts);
}

static long now() { time_t t = time(nullptr); return t > 1700000000 ? (long)t : 0; }  // 0 = jam belum sinkron

// ---------- MQTT ----------
static String topic(const char* leaf) { return "adji/power/" + cfg.id + "/" + leaf; }

static void mqttStep() {
  static uint32_t lastTry = 0, lastPub = 0, wait = 0;
  static int lastMask[3] = {-1, -1, -1};
  if (cfg.host.isEmpty() || WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (millis() - lastTry < wait) return;
    const String st = topic("status"), cid = "adji-" + cfg.id;
    const bool ok = mqtt.connect(cid.c_str(), cfg.muser.isEmpty() ? nullptr : cfg.muser.c_str(), cfg.muser.isEmpty() ? nullptr : cfg.mpass.c_str(), st.c_str(), 1, true, "offline");
    lastTry = millis();
    wait = ok ? 5000 : constrain(wait * 2, 5000u, 60000u);
    if (!ok) return;
    mqtt.publish(st.c_str(), "online", true);
    for (int& m : lastMask) m = -1;  // kirim ulang status alarm setelah tersambung
  }
  mqtt.loop();
  static const char* leaf[3] = {"l1", "l2", "l3"};
  static const char* al[3] = {"alarm/l1", "alarm/l2", "alarm/l3"};
  Phase p[3];
  snapshot(p);
  char b[200];
  for (int k = 0; k < 3; k++) {
    const int m = p[k].alarms.mask();
    if (m == lastMask[k]) continue;
    snprintf(b, sizeof b, "{\"lost\":%s,\"low\":%s,\"high\":%s,\"over\":%s,\"ts\":%ld}", m & AL_LOST ? "true" : "false", m & AL_LOW ? "true" : "false", m & AL_HIGH ? "true" : "false", m & AL_OVER ? "true" : "false", now());
    if (mqtt.publish(topic(al[k]).c_str(), b, true)) lastMask[k] = m;
  }
  if (millis() - lastPub < PUBLISH_MS) return;
  lastPub = millis();
  for (int k = 0; k < 3; k++) {
    phaseJson(b, sizeof b, p[k], now());
    mqtt.publish(topic(leaf[k]).c_str(), b);
  }
  totalJson(b, sizeof b, p, now());
  mqtt.publish(topic("total").c_str(), b);
}

// ---------- Web ----------
static bool allowed(bool write = false) {
  if (!web.authenticate("admin", cfg.admin.c_str())) {
    web.requestAuthentication(DIGEST_AUTH, PRODUCT);
    return false;
  }
  if (write && web.header("X-Token") != token) {  // cegah permintaan dari situs lain
    web.send(403, "text/plain", "Muat ulang halaman lalu coba lagi.");
    return false;
  }
  return true;
}

static String quote(const String& s) {
  String o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c >= 0x20) o += c;
  }
  return o + "\"";
}

static bool parseNum(const char* name, float lo, float hi, float& out) {
  const String s = web.arg(name);
  char* end;
  const float v = strtof(s.c_str(), &end);
  if (s.isEmpty() || *end || !(v >= lo && v <= hi)) return false;
  out = v;
  return true;
}

static void saveConfig() {
  if (!allowed(true)) return;
  const String ssid = web.arg("ssid"), wpass = web.arg("wpass"), id = web.arg("id"), host = web.arg("host"), mpass = web.arg("mpass"), muser = web.arg("muser");
  auto bad = [](const char* m) { web.send(400, "text/plain", m); };
  if (ssid.isEmpty() || ssid.length() > 32) return bad("SSID harus 1 sampai 32 karakter.");
  if (wpass.length() && (wpass.length() < 8 || wpass.length() > 63)) return bad("Password WiFi harus 8 sampai 63 karakter.");
  if (id.isEmpty() || id.length() > 24) return bad("ID alat harus 1 sampai 24 karakter.");
  for (char c : id)
    if (!islower(c) && !isdigit(c) && c != '-') return bad("ID alat hanya boleh huruf kecil, angka, dan tanda hubung.");
  if (host.length() > 63 || muser.length() > 32 || mpass.length() > 63) return bad("Isian MQTT terlalu panjang.");
  float port, ct, vmin, vmax, imax;
  if (!parseNum("port", 1, 65535, port)) return bad("Port MQTT tidak valid.");
  if (!parseNum("ct", 0.1, 1000, ct)) return bad("Faktor CT harus 0,1 sampai 1000.");
  if (!parseNum("vmin", 80, 260, vmin) || !parseNum("vmax", 80, 260, vmax) || vmin + 5 > vmax) return bad("Batas tegangan harus 80 sampai 260 V dan berjarak minimal 5 V.");
  if (!parseNum("imax", 1, 100 * ct, imax)) return bad("Batas arus di luar kemampuan ukur.");
  prefs.putString("ssid", ssid);
  if (wpass.length()) prefs.putString("wpass", wpass);
  else if (ssid != cfg.ssid) prefs.remove("wpass");  // jaringan baru tanpa password = terbuka
  prefs.putString("id", id);
  prefs.putString("host", host);
  prefs.putUShort("port", (uint16_t)port);
  prefs.putString("muser", muser);
  if (mpass.length()) prefs.putString("mpass", mpass);
  prefs.putFloat("ct", ct);
  prefs.putFloat("vmin", vmin);
  prefs.putFloat("vmax", vmax);
  prefs.putFloat("imax", imax);
  web.send(200, "text/plain", "Tersimpan. Alat mulai ulang.");
  restartAt = millis() + 800;
}

static void startWeb() {
  static const char* headers[] = {"X-Token"};
  web.collectHeaders(headers, 1);
  web.on("/", HTTP_GET, [] { if (allowed()) web.send_P(200, "text/html", PAGE); });
  web.on("/api/live", HTTP_GET, [] {
    if (!allowed()) return;
    Phase p[3];
    snapshot(p);
    char b[220];
    String o = "{\"id\":" + quote(cfg.id) + ",\"fw\":\"" FW_VERSION "\",\"rssi\":" + String(WiFi.RSSI()) + ",\"mqtt\":" + (mqtt.connected() ? "true" : "false") + ",\"phases\":[";
    for (int k = 0; k < 3; k++) {
      phaseJson(b, sizeof b, p[k], now());
      o += String(k ? "," : "") + "{\"name\":\"L" + String(k + 1) + "\",\"ok\":" + String(p[k].ok) + ",\"fail\":" + String(p[k].fail) + "," + (b + 1);
    }
    totalJson(b, sizeof b, p, now());
    o += String("],\"total\":") + b + "}";
    web.send(200, "application/json", o);
  });
  web.on("/api/config", HTTP_GET, [] {  // password tidak pernah dikirim balik
    if (!allowed()) return;
    web.send(200, "application/json", "{\"token\":\"" + token + "\",\"ssid\":" + quote(cfg.ssid) + ",\"id\":" + quote(cfg.id) + ",\"host\":" + quote(cfg.host) + ",\"port\":" + cfg.port + ",\"muser\":" + quote(cfg.muser) + ",\"ct\":" + String(cfg.ct, 3) + ",\"vmin\":" + String(cfg.lim.vmin, 1) + ",\"vmax\":" + String(cfg.lim.vmax, 1) + ",\"imax\":" + String(cfg.lim.imax, 1) + "}");
  });
  web.on("/api/config", HTTP_POST, saveConfig);
  web.on("/api/address", HTTP_POST, [] {
    if (!allowed(true)) return;
    const int a = web.arg("addr").toInt();
    if (a < 1 || a > 3) return web.send(400, "text/plain", "Alamat harus 1, 2, atau 3.");
    if (setPzemAddress(a)) web.send(200, "text/plain", "Berhasil. PZEM menjawab di alamat " + String(a) + ".");
    else web.send(502, "text/plain", "PZEM tidak menjawab. Periksa kabel data dan tegangan AC di modul.");
  });
  web.begin();
}

static void startSetup() {
  setupMode = true;
  setupSince = millis();
  WiFi.mode(cfg.ssid.isEmpty() ? WIFI_AP : WIFI_AP_STA);
  WiFi.softAP(("ADJI-" + cfg.id).c_str(), cfg.admin.c_str());
  Serial.printf("Mode setup: WiFi ADJI-%s, user admin, password %s, http://%s\n", cfg.id.c_str(), cfg.admin.c_str(), WiFi.softAPIP().toString().c_str());
}

// ---------- OLED, tombol, LED ----------
static void drawOled() {
  static uint32_t last = 0;
  if (!hasOled || millis() - last < 500) return;
  last = millis();
  Phase p[3];
  snapshot(p);
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  if (setupMode) {
    oled.printf("MODE SETUP\n\nWiFi:\nADJI-%s\nPass: %s\nUser: admin\n%s", cfg.id.c_str(), cfg.admin.c_str(), WiFi.softAPIP().toString().c_str());
  } else if (page < 3) {
    const Phase& a = p[page];
    oled.printf("L%d", page + 1);
    if (!a.valid) {
      oled.setCursor(0, 24);
      oled.print(a.alarms.lost.on ? "TIDAK MERESPONS\nFasa padam atau\nkabel data lepas" : "Menunggu data");
    } else {
      const uint8_t m = a.alarms.mask();
      if (m) { oled.setCursor(40, 0); oled.print(m & AL_OVER ? "BEBAN LEBIH" : m & AL_HIGH ? "TEGANGAN TINGGI" : "TEGANGAN RENDAH"); }
      oled.setTextSize(2);
      oled.setCursor(0, 14); oled.printf("%.1f V", a.v);
      oled.setCursor(0, 32); oled.printf("%.1f A", a.i);
      oled.setTextSize(1);
      oled.setCursor(0, 54); oled.printf("%.2f kW  PF %.2f", a.p / 1000, a.pf);
    }
  } else {
    float w = 0; double e = 0;
    for (auto& a : p) { if (a.valid) w += a.p; e += a.energy.kwh; }
    oled.print("TOTAL");
    oled.setTextSize(2);
    oled.setCursor(0, 14); oled.printf("%.2f kW", w / 1000);
    oled.setTextSize(1);
    oled.setCursor(0, 36); oled.printf("%.2f kWh\nMQTT %s\n%s", e, mqtt.connected() ? "OK" : "putus", WiFi.localIP().toString().c_str());
  }
  oled.display();
}

static void buttonStep() {
  static bool down = false, held = false;
  static uint32_t since = 0, edge = 0;
  const bool b = digitalRead(PIN_BUTTON) == LOW;
  if (b != down && millis() - edge > 30) {
    edge = millis(); down = b;
    if (b) { since = millis(); held = false; }
    else if (!held) page = (page + 1) % 4;
  }
  if (down && !held && millis() - since > HOLD_SETUP_MS) { held = true; startSetup(); }
}

static void ledStep() {
  bool alarm = false;
  {
    Lock l(dataLock);
    for (auto& p : phases) alarm |= p.alarms.mask() != 0;
  }
  // kedip cepat = alarm, kedip lambat = MQTT belum tersambung, menyala = normal
  digitalWrite(PIN_LED, alarm ? (millis() / 125) & 1 : mqtt.connected() ? HIGH : (millis() / 1000) & 1);
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // jangan macet saat USB tidak terpasang
#endif
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  dataLock = xSemaphoreCreateMutex();
  busLock = xSemaphoreCreateMutex();
  prefs.begin("adji", false);
  loadSettings();
  token = randomKey(24);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.beginTransmission(0x3C);
  hasOled = Wire.endTransmission() == 0 && oled.begin(SSD1306_SWITCHCAPVCC, 0x3C, true, false);

  Serial1.begin(9600, SERIAL_8N1, PIN_PZEM_RX, PIN_PZEM_TX);
  esp_task_wdt_init(30, true);
  esp_task_wdt_add(nullptr);
  xTaskCreate(pollTask, "pzem", 4096, nullptr, 2, nullptr);

  WiFi.persistent(false);
  WiFi.setHostname(("adji-" + cfg.id).c_str());
  if (cfg.ssid.isEmpty()) {
    startSetup();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.ssid.c_str(), cfg.wpass.c_str());
  }
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  mqtt.setServer(cfg.host.c_str(), cfg.port);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(5);
  startWeb();
}

void loop() {
  esp_task_wdt_reset();
  web.handleClient();
  mqttStep();
  buttonStep();
  drawOled();
  ledStep();

  static uint32_t offSince = 0;
  if (cfg.ssid.isEmpty() || WiFi.status() == WL_CONNECTED) offSince = millis();
  else if (millis() - offSince > 60000) { WiFi.reconnect(); offSince = millis(); }

  if (setupMode && !cfg.ssid.isEmpty() && millis() - setupSince > SETUP_AP_MS) {
    setupMode = false;
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
  }
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) {
    saveEnergy();
    ESP.restart();
  }
  delay(2);
}
