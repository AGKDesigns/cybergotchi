// Hardware: display, touch, IMU, battery, clock, backlight.
// Waveshare ESP32-S3-Touch-LCD-1.28. Pins from the Waveshare wiki.
#pragma once
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>
#include <sys/time.h>
#include "secrets.h"
#ifndef WEATHER_LAT
#define WEATHER_LAT ""
#define WEATHER_LON ""
#endif

#define LCD_DC   8
#define LCD_CS   9
#define LCD_SCK  10
#define LCD_MOSI 11
#define LCD_MISO 12
#define LCD_RST  14
#define LCD_BL   2
#define I2C_SDA  6
#define I2C_SCL  7
#define TP_RST   13
#define BAT_ADC  1

// Local time zone (POSIX form). Japan: "JST-9".
#define TIME_ZONE "JST-9"

Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI, LCD_MISO);
Arduino_GFX *panel = new Arduino_GC9A01(bus, LCD_RST, 0, true);
Arduino_Canvas *gfx = new Arduino_Canvas(240, 240, panel);
Preferences prefs;

// ================================================================ touch
// CST816S at 0x15. We do our own tap / swipe detection from coordinates.

struct Input {
  bool down = false;          // finger on the glass right now
  int x = 0, y = 0;           // where
  bool tap = false;           // this frame: a tap ended at (tx, ty)
  int tx = 0, ty = 0;
  int swipe = 0;              // this frame: -1 left, +1 right, 0 none
  int swipeV = 0;             // this frame: -1 up, +1 down, 0 none
  bool moved = false;         // finger moved this frame (for stroking)
};
Input in;

static int tdX, tdY, tlX, tlY;
static uint32_t tdMs;
static bool tWas = false;

void touchBegin() {
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW); delay(10);
  digitalWrite(TP_RST, HIGH); delay(60);
  Wire.beginTransmission(0x15);           // keep it awake: no auto-sleep
  Wire.write(0xFE); Wire.write(0x01);
  Wire.endTransmission();
}

bool touchRaw(int &x, int &y) {
  Wire.beginTransmission(0x15);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)0x15, (uint8_t)5) != 5) return false;
  uint8_t n = Wire.read();
  uint8_t xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  if (n == 0) return false;
  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return x < 240 && y < 240;
}

void touchUpdate() {
  in.tap = false; in.swipe = 0; in.swipeV = 0; in.moved = false;
  int x, y;
  bool d = touchRaw(x, y);
  if (d) {
    if (!tWas) { tdX = x; tdY = y; tdMs = millis(); }
    in.moved = tWas && (abs(x - tlX) + abs(y - tlY) > 2);
    tlX = x; tlY = y;
    in.x = x; in.y = y;
  } else if (tWas) {
    int dx = tlX - tdX, dy = tlY - tdY;
    if (abs(dx) > 50 && abs(dx) > 2 * abs(dy)) in.swipe = dx < 0 ? -1 : 1;
    else if (abs(dy) > 50 && abs(dy) > 2 * abs(dx)) in.swipeV = dy < 0 ? -1 : 1;
    else if (abs(dx) + abs(dy) < 25 && millis() - tdMs < 600) { in.tap = true; in.tx = tdX; in.ty = tdY; }
  }
  in.down = d;
  tWas = d;
}

// ================================================================ IMU
// QMI8658. Needs a soft reset or its data can stay frozen.

uint8_t imuAddr = 0;
float accX = 0, accY = 0, accZ = 1;      // g, chip axes
float gravX = 0, gravY = 1;              // screen axes: x right, y down

static bool imuWrite(uint8_t r, uint8_t v) {
  Wire.beginTransmission(imuAddr); Wire.write(r); Wire.write(v);
  return Wire.endTransmission() == 0;
}
static int imuRead(uint8_t r, uint8_t *b, uint8_t n) {
  Wire.beginTransmission(imuAddr); Wire.write(r);
  if (Wire.endTransmission(false) != 0) return 0;
  int got = Wire.requestFrom(imuAddr, n);
  for (int i = 0; i < got; i++) b[i] = Wire.read();
  return got;
}

void imuBegin() {
  for (uint8_t a : {0x6B, 0x6A}) {
    imuAddr = a; uint8_t id = 0;
    if (imuRead(0x00, &id, 1) == 1 && id == 0x05) break;
    imuAddr = 0;
  }
  if (!imuAddr) { Serial.println("QMI8658 not found"); return; }
  imuWrite(0x60, 0xB0); delay(20);
  for (int i = 0; i < 50; i++) { uint8_t r = 0; if (imuRead(0x4D, &r, 1) == 1 && r == 0x80) break; delay(10); }
  imuWrite(0x02, 0x40);   // auto-increment
  imuWrite(0x03, 0x15);   // +-4 g, 250 Hz
  imuWrite(0x06, 0x00);
  imuWrite(0x08, 0x01);   // accel on
}

void imuUpdate() {
  if (!imuAddr) return;
  uint8_t st = 0, d[6];
  if (imuRead(0x2E, &st, 1) != 1 || !(st & 0x01)) return;
  if (imuRead(0x35, d, 6) != 6) return;
  accX = (int16_t)(d[0] | d[1] << 8) / 8192.0f;
  accY = (int16_t)(d[2] | d[3] << 8) / 8192.0f;
  accZ = (int16_t)(d[4] | d[5] << 8) / 8192.0f;
  // mapping found on the real board: tilt matches the screen this way
  gravX = accY;
  gravY = -accX;
}

// ================================================================ battery
// No charge-status pin: battery is on GPIO1 through 200k/100k, and USB is
// guessed from how that voltage moves. Plugging in lifts it 150-200 mV
// within seconds and unplugging drops it as fast; slower drifts (the battery
// recovering when the screen sleeps) are ignored. On USB the charger alone
// holds the pin at ~4.14 V; a battery still charging holds it lower.
// Plugging into a computer resets the board, so the last on-battery voltage
// is kept in flash to compare against at boot.

const float BAT_SCALE = 3.0f;
float vFast = 0, vSlow = 0, savedV = 0;
bool onUsb = false, bootChecked = false, allowSave = true;
int lastBattPct = -1;
uint32_t lastBatMs = 0, lastSaveMs = 0, lastLongMs = 0;
float secHist[180]; int secIdx = 0, secN = 0;          // one a second (H command)

// for the diagnostics page: what was measured, and why each guess was made
float vRaw = 0, vNoise = 0;                             // last reading, spread of its 8 samples
const char *usbWhy = "not decided yet";                 // the rule behind the current USB guess
uint32_t usbWhyMs = 0;
struct LongPt { float v; uint8_t st; };                 // st: 0 battery, 1 charging, 2 USB idle
LongPt longHist[180]; int longIdx = 0, longN = 0;       // one every 10 s: 30 minutes
struct PowerEvent { uint32_t ms; uint8_t st; float v; const char *why; };
PowerEvent powerLog[6]; int powerLogN = 0;              // newest first
uint8_t lastLoggedSt = 255;

static void setUsb(bool on, const char *why) {
  if (on == onUsb) return;
  if (!on) allowSave = true;
  onUsb = on; usbWhy = why; usbWhyMs = millis();
}

// The screen, the CPU and WiFi all load the battery. When that load drops
// (screen off, WiFi done) the battery voltage springs back up a little, and
// that must not look like a charger being plugged in.
extern volatile bool netBusy;
extern uint8_t blLevel;
uint32_t loadChangeMs = 0;

int voltsToPct(float v) {
  const float p[][2] = {{3.30, 0}, {3.60, 10}, {3.70, 30}, {3.78, 50},
                        {3.87, 70}, {4.00, 85}, {4.10, 95}, {4.20, 100}};
  if (v <= p[0][0]) return 0;
  for (int i = 1; i < 8; i++)
    if (v < p[i][0]) return p[i - 1][1] + (v - p[i - 1][0]) / (p[i][0] - p[i - 1][0]) * (p[i][1] - p[i - 1][1]);
  return 100;
}

uint8_t battState() { return !onUsb ? 0 : vFast < 4.13f ? 1 : 2; }

void batteryBegin() {
  analogReadResolution(12);
  savedV = prefs.getFloat("v", 0);
  if (savedV > 0) lastBattPct = voltsToPct(savedV);
}

void batteryUpdate() {
  uint32_t now = millis();
  if (now - lastBatMs < 100) return;
  lastBatMs = now;
  uint32_t mv = 0, lo = 99999, hi = 0;
  for (int i = 0; i < 8; i++) { uint32_t r = analogReadMilliVolts(BAT_ADC); mv += r; lo = min(lo, r); hi = max(hi, r); }
  float v = mv / 8000.0f * BAT_SCALE;
  vRaw = v; vNoise = (hi - lo) / 1000.0f * BAT_SCALE;
  if (vFast == 0) vFast = vSlow = v;
  vFast += (v - vFast) * 0.10f;
  vSlow += (v - vSlow) * 0.0017f;

  if (!bootChecked && now > 6000) {
    bootChecked = true;
    // at the charger's level (4.13 V+) when the battery was lower last time, or well above it
    if (savedV > 0 && vFast >= 4.13f && savedV < 4.10f) setUsb(true, "boot: at charger level");
    else if (savedV > 0 && vFast > savedV + 0.06f) setUsb(true, "boot: 60mV over saved");
    else if (!onUsb) { usbWhy = "boot: near saved V"; usbWhyMs = now; }
  }
  if (!onUsb && bootChecked && now - lastSaveMs > 60000) {
    lastSaveMs = now;
    // never save the charger's level: if USB was missed, that would hide it next boot too
    if ((allowSave || vFast < savedV) && vFast < 4.12f) { savedV = vFast; prefs.putFloat("v", vFast); allowSave = false; }
  }
  if (!onUsb && bootChecked) lastBattPct = voltsToPct(vFast);

  static bool lastNet = false; static uint8_t lastBl = 255;
  if (netBusy != lastNet || blLevel != lastBl) loadChangeMs = now;
  lastNet = netBusy; lastBl = blLevel;

  static uint32_t lastSec = 0;
  if (now - lastSec >= 1000) {            // 1 Hz history (H command, and the step test)
    lastSec = now;
    secHist[secIdx] = vFast; secIdx = (secIdx + 1) % 180; if (secN < 180) secN++;
    // Plugging in lifts the battery pin 150-200 mV within seconds, and
    // unplugging drops it as fast. Only a step that big counts, and not just
    // after the load changed.
    if (bootChecked && secN > 6) {
      float d = secHist[(secIdx - 1 + 180) % 180] - secHist[(secIdx - 7 + 180) % 180];
      bool quiet = !netBusy && now - loadChangeMs > 8000;
      if (d > 0.06f && quiet) setUsb(true, "jumped 60mV in 6s");
      if (d < -0.06f && (quiet || d < -0.12f)) setUsb(false, "dropped 60mV in 6s");
    }
  }
  if (now - lastLongMs >= 10000 || longN == 0) {
    lastLongMs = now;
    longHist[longIdx] = {vFast, battState()}; longIdx = (longIdx + 1) % 180; if (longN < 180) longN++;
    // backstop: a charging battery never slides down for minutes on end
    if (onUsb && longN >= 21 && now - usbWhyMs > 200000) {
      auto at = [](int back) { return longHist[(longIdx - 1 - back + 360) % 180].v; };
      float recent = (at(0) + at(1) + at(2)) / 3, before = (at(18) + at(19) + at(20)) / 3;
      if (before - recent > 0.03f) setUsb(false, "fell for 3 min");
    }
  }
  if (bootChecked) {                        // log every change of what we show
    uint8_t st = battState();
    if (st != lastLoggedSt) {
      lastLoggedSt = st;
      memmove(powerLog + 1, powerLog, 5 * sizeof(PowerEvent));
      powerLog[0] = {now, st, vFast, st == 1 && onUsb && usbWhyMs + 1000 < now ? "dipped under 4.13V" :
                                     st == 2 && usbWhyMs + 1000 < now ? "rose over 4.13V" : usbWhy};
      if (powerLogN < 6) powerLogN++;
      static const char *NAME[] = {"BATTERY", "CHARGING", "USB IDLE"};
      Serial.printf("power: %s at %.3fV (%s) up=%lus\n", NAME[st], vFast, powerLog[0].why, now / 1000);
    }
  }
}

bool battCharging() { return onUsb && vFast < 4.13f; }     // battery in and taking charge
int  battPct() { return onUsb ? (lastBattPct >= 0 ? lastBattPct : 100) : voltsToPct(vFast); }

// ================================================================ clock
// Set by WiFi (secrets.h) or over serial ("T<unix seconds>"). Lost when the
// board loses power, which includes being plugged into the Mac.

bool timeSynced = false;
bool serialTravel = false;        // C over serial: Fluffy goes to the other place
bool serialDiag = false;
bool serialFluffy = false;        // F over serial: show Fluffy's screen          // D over serial: toggle the diagnostics page

void setClock(time_t t) {
  struct timeval tv = {t, 0};
  settimeofday(&tv, nullptr);
  timeSynced = true;
  prefs.putULong("t", (uint32_t)t);
}

void clockBegin() {
  setenv("TZ", TIME_ZONE, 1); tzset();
}

// serial commands: T<unix seconds> sets the clock, Q prints status
void clockUpdate() {
  // serial: T<unix seconds>
  static char buf[24]; static int n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      buf[n] = 0;
      if (n > 1 && buf[0] == 'T') { setClock((time_t)atol(buf + 1)); Serial.println("time set"); }
      if (n == 1 && buf[0] == 'H') {
        for (int i = 0; i < secN; i++) Serial.printf("%.3f%c", secHist[(secIdx - secN + i + 180) % 180], i % 10 == 9 ? '\n' : ' ');
        Serial.println();
      }
      if (n == 1 && buf[0] == 'D') serialDiag = true;
      if (n == 1 && buf[0] == 'C') serialTravel = true;
      if (n == 1 && buf[0] == 'F') serialFluffy = true;
      if (n == 1 && buf[0] == 'S') {          // screenshot: the last frame, raw RGB565
        Serial.print("SHOT\n"); Serial.flush();
        Serial.write((const uint8_t *)gfx->getFramebuffer(), 240 * 240 * 2); Serial.flush();
      }
      if (n == 1 && buf[0] == 'Q') {
        struct tm t; time_t now = time(nullptr); localtime_r(&now, &t);
        Serial.printf("time %02d:%02d:%02d synced=%d up=%lus bat=%.2fV usb=%d chg=%d pct=%d reset=%d\n",
                      t.tm_hour, t.tm_min, t.tm_sec, timeSynced, millis() / 1000, vFast, onUsb, battCharging(), battPct(), (int)esp_reset_reason());
        extern String netLog; extern volatile int wifiReason;
        Serial.print(netLog);
        Serial.printf("wifi reason %d, status %d\n", wifiReason, (int)WiFi.status());
      }
      n = 0;
    } else if (n < 23) buf[n++] = c;
  }
}

bool localNow(struct tm &t) {
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return timeSynced;
}

// ================================================================ backlight
// Dims after a while with no touch or movement, then switches off.

uint32_t lastActivityMs = 0;
uint8_t blLevel = 255;
float lastAx = 0, lastAy = 0;

void activity() { lastActivityMs = millis(); }

bool backlightUpdate() {      // returns false when the screen is off
  if (in.down) activity();
  if (fabsf(accX - lastAx) + fabsf(accY - lastAy) > 0.12f) activity();
  lastAx = accX; lastAy = accY;
  uint32_t idle = millis() - lastActivityMs;
  uint8_t want = idle < 60000 ? 255 : idle < 180000 ? 40 : 0;
  if (want != blLevel) {
    // ease toward the target
    blLevel = want > blLevel ? want : max((int)want, blLevel - 8);
    analogWrite(LCD_BL, blLevel);
  }
  return blLevel > 0;
}
