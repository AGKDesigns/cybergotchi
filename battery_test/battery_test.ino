// Battery / charging test for the Waveshare ESP32-S3-Touch-LCD-1.28
// in the tamagotchi case.
//
// Balls roll around under real gravity (QMI8658 IMU), and the top of the
// screen shows battery %, voltage and a charging bolt.
//
// The board has no "charging" signal we can read (ETA6096 charger, only
// the battery voltage reaches the ESP32, on GPIO1 through 200k/100k), so
// charging is inferred from the voltage:
//   * plugging USB in makes the voltage jump up, unplugging makes it drop
//   * failing that, a steady climb over a couple of minutes means charging
// Tap the screen to switch to a graph of the last ~10 minutes of voltage.
//
// Libraries: "GFX Library for Arduino" (moononournation).
// Board: ESP32S3 Dev Module.

#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <Preferences.h>

#define BLACK RGB565_BLACK
#define WHITE RGB565_WHITE

// ---- pins (Waveshare wiki "Pin connection" table) ----
#define LCD_DC   8
#define LCD_CS   9
#define LCD_SCK  10
#define LCD_MOSI 11
#define LCD_MISO 12
#define LCD_RST  14
#define LCD_BL   2
#define I2C_SDA  6
#define I2C_SCL  7
#define TP_INT   5
#define TP_RST   13
#define BAT_ADC  1

// Battery voltage = ADC pin voltage x this. 3.0 for the 200k/100k divider;
// nudge it if the screen disagrees with a multimeter on the battery leads.
const float BAT_SCALE = 3.0f;

Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI, LCD_MISO);
Arduino_GFX *panel = new Arduino_GC9A01(bus, LCD_RST, 0 /* rotation */, true /* IPS */);
Arduino_Canvas *gfx = new Arduino_Canvas(240, 240, panel);

// ---------------------------------------------------------------- battery

float vFast = 0, vSlow = 0;           // EMAs, ~1 s and ~60 s
bool  charging = false;
int   lastBattPct = -1;              // last % read on battery, shown while on USB
Preferences prefs;
float savedV = 0;                     // battery voltage saved before the last reset
bool  bootChecked = false;
bool  allowSave = true;               // next save may go up (after boot / unplug)
uint32_t lastSaveMs = 0;
uint32_t lastSampleMs = 0, lastHistMs = 0;

const int HIST_N = 120;               // one point every 5 s = 10 minutes
float hist[HIST_N];
int   histLen = 0;

float rawMin = 99, rawMax = 0;          // spread of single readings, for the log

float readBattery() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) {
    uint32_t m = analogReadMilliVolts(BAT_ADC);
    float v = m / 1000.0f * BAT_SCALE;
    rawMin = min(rawMin, v); rawMax = max(rawMax, v);
    mv += m;
  }
  return mv / 8.0f / 1000.0f * BAT_SCALE;
}

// Rough LiPo resting curve. Under charge the voltage reads high, so %
// overstates while plugged in - fine for a test.
int batteryPercent(float v) {
  const float pts[][2] = {{3.30, 0}, {3.60, 10}, {3.70, 30}, {3.78, 50},
                          {3.87, 70}, {4.00, 85}, {4.10, 95}, {4.20, 100}};
  if (v <= pts[0][0]) return 0;
  for (int i = 1; i < 8; i++)
    if (v < pts[i][0]) {
      float t = (v - pts[i - 1][0]) / (pts[i][0] - pts[i - 1][0]);
      return (int)(pts[i - 1][1] + t * (pts[i][1] - pts[i - 1][1]));
    }
  return 100;
}

void updateBattery() {
  uint32_t now = millis();
  if (now - lastSampleMs < 100) return;
  lastSampleMs = now;

  float v = readBattery();
  if (vFast == 0) { vFast = vSlow = v; }
  vFast += (v - vFast) * 0.10f;       // ~1 s
  vSlow += (v - vSlow) * 0.0017f;     // ~60 s

  // plug in / unplug: the fast average jumps away from the slow one
  // (with the switch on and a part-charged battery, plugging in only lifts
  // the reading a few hundredths of a volt)
  bool wasCharging = charging;
  if (vFast - vSlow > 0.03f) charging = true;
  if (vSlow - vFast > 0.05f) charging = false;
  if (wasCharging && !charging) allowSave = true;   // just unplugged

  // Plugging into a computer resets the board, so there is no jump to see.
  // Instead compare with the voltage saved before the reset: a switched-off
  // battery cannot gain 0.08 V, so a higher reading means USB.
  if (!bootChecked && now > 6000) {
    bootChecked = true;
    if (savedV > 0 && vFast > savedV + 0.08f) charging = true;
    Serial.printf("boot check: now %.3f V, saved %.3f V -> %s\n", vFast, savedV, charging ? "USB" : "battery");
  }
  // every minute on battery, remember the voltage for next boot
  // Only ever lower than last time, except the first save after a boot or an
  // unplug: on battery the voltage only falls, so an upward creep means we
  // are on USB without having noticed.
  if (!charging && bootChecked && now - lastSaveMs > 60000) {
    lastSaveMs = now;
    if (allowSave || vFast < savedV) {
      savedV = vFast;
      prefs.putFloat("v", vFast);
      allowSave = false;
    }
  }
  if (!charging && bootChecked) lastBattPct = batteryPercent(vFast);

  if (now - lastHistMs >= 5000 || histLen == 0) {
    lastHistMs = now;
    if (histLen < HIST_N) hist[histLen++] = vFast;
    else { memmove(hist, hist + 1, (HIST_N - 1) * sizeof(float)); hist[HIST_N - 1] = vFast; }

    // trend over the last 2 minutes (e.g. booted while plugged in)
    if (histLen >= 25) {
      float rise = hist[histLen - 1] - hist[histLen - 25];
      // on battery the voltage only falls, so a steady climb means charging
      if (rise > 0.015f) charging = true;
    }
  }
}

// ---------------------------------------------------------------- IMU
// QMI8658, driven directly (SensorLib's old wrapper crashes in begin()).

uint8_t imuAddr = 0;
float dbgAx = 0, dbgAy = 0, dbgAz = 0;

bool imuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

int imuRead(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0;
  int got = Wire.requestFrom(imuAddr, n);
  for (int i = 0; i < got; i++) buf[i] = Wire.read();
  return got;
}

void imuBegin() {
  for (uint8_t a : {0x6B, 0x6A}) {
    imuAddr = a;
    uint8_t id = 0;
    if (imuRead(0x00, &id, 1) == 1 && id == 0x05) break;   // WHO_AM_I
    imuAddr = 0;
  }
  if (!imuAddr) { Serial.println("QMI8658 not found - balls fall straight down"); return; }

  // Soft reset first: whatever ran before may have left the data locked.
  imuWrite(0x60, 0xB0);
  delay(20);
  for (int i = 0; i < 50; i++) {                // RST_RESULT reads 0x80 when done
    uint8_t r = 0;
    if (imuRead(0x4D, &r, 1) == 1 && r == 0x80) break;
    delay(10);
  }
  imuWrite(0x02, 0x40);   // CTRL1: register auto-increment
  imuWrite(0x03, 0x15);   // CTRL2: accel +-4 g, 250 Hz
  imuWrite(0x06, 0x00);   // CTRL5: no low-pass
  imuWrite(0x08, 0x01);   // CTRL7: accel on, no sync/locking
  Serial.printf("QMI8658 at 0x%02X\n", imuAddr);
}

// Gravity in screen pixels/frame^2. x right, y down as you look at the screen.
float gxLast = 0, gyLast = 0.35f;
void imuGravity(float &gx, float &gy) {
  gx = gxLast; gy = gyLast;
  if (!imuAddr) return;
  uint8_t st = 0;
  if (imuRead(0x2E, &st, 1) != 1 || !(st & 0x01)) return;   // STATUS0: new accel data
  uint8_t d[6];
  if (imuRead(0x35, d, 6) != 6) return;
  float x = (int16_t)(d[0] | d[1] << 8) / 8192.0f;   // g
  float y = (int16_t)(d[2] | d[3] << 8) / 8192.0f;
  float z = (int16_t)(d[4] | d[5] << 8) / 8192.0f;
  dbgAx = x; dbgAy = y; dbgAz = z;
  // Signs depend on how the chip sits on the board:
  // if balls fall the wrong way, flip one or both of these.
  // turned 90 degrees from the first guess, which fell to the right
  gx = gxLast =  y * 0.35f;
  gy = gyLast = -x * 0.35f;
}

// ---------------------------------------------------------------- touch

bool touched() {
  // CST816S at 0x15: register 0x02 = number of fingers
  Wire.beginTransmission(0x15);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)0x15, (uint8_t)1) != 1) return false;
  return Wire.read() > 0;
}

// ---------------------------------------------------------------- balls

const int N = 70;
const float R = 6, CX = 120, CY = 120, ARENA = 118;
struct Ball { float x, y, vx, vy; uint16_t c; } b[N];

void ballsInit() {
  for (int i = 0; i < N; i++) {
    float a = random(0, 6283) / 1000.0f, r = random(0, 90);
    b[i] = {CX + cosf(a) * r, CY + sinf(a) * r, 0, 0,
            gfx->color565(random(60, 255), random(60, 255), random(60, 255))};
  }
}

void ballsStep(float gx, float gy) {
  for (int i = 0; i < N; i++) {
    b[i].vx = (b[i].vx + gx) * 0.995f;
    b[i].vy = (b[i].vy + gy) * 0.995f;
    b[i].x += b[i].vx; b[i].y += b[i].vy;
    float dx = b[i].x - CX, dy = b[i].y - CY, d = sqrtf(dx * dx + dy * dy);
    if (d > ARENA - R) {                     // bounce off the round edge
      float nx = dx / d, ny = dy / d;
      b[i].x = CX + nx * (ARENA - R); b[i].y = CY + ny * (ARENA - R);
      float vn = b[i].vx * nx + b[i].vy * ny;
      if (vn > 0) { b[i].vx -= 1.6f * vn * nx; b[i].vy -= 1.6f * vn * ny; }
    }
  }
  for (int i = 0; i < N; i++)
    for (int j = i + 1; j < N; j++) {
      float dx = b[j].x - b[i].x, dy = b[j].y - b[i].y, d2 = dx * dx + dy * dy;
      if (d2 >= 4 * R * R || d2 < 1e-4f) continue;
      float d = sqrtf(d2), nx = dx / d, ny = dy / d, push = (2 * R - d) / 2;
      b[i].x -= nx * push; b[i].y -= ny * push;
      b[j].x += nx * push; b[j].y += ny * push;
      float vn = (b[j].vx - b[i].vx) * nx + (b[j].vy - b[i].vy) * ny;
      if (vn < 0) {
        float k = 0.9f * vn;
        b[i].vx += k * nx; b[i].vy += k * ny;
        b[j].vx -= k * nx; b[j].vy -= k * ny;
      }
    }
}

// ---------------------------------------------------------------- drawing

void drawBolt(int x, int y, uint16_t c) {
  gfx->fillTriangle(x + 6, y, x, y + 11, x + 6, y + 9, c);
  gfx->fillTriangle(x + 4, y + 9, x + 10, y + 7, x + 3, y + 20, c);
}

void drawBatteryHud() {
  // on USB the pin shows the charger's voltage, not the battery's
  int pct = charging ? (lastBattPct >= 0 ? lastBattPct : 100) : batteryPercent(vFast);
  uint16_t c = pct > 50 ? RGB565(80, 220, 120) : pct > 20 ? RGB565(240, 200, 60) : RGB565(240, 70, 60);
  // On USB the charger alone sits at ~4.14 V. A connected battery that is
  // still charging holds the pin below that; switched off (or full) it doesn't.
  bool battIn = charging && vFast < 4.13f;
  if (battIn) c = RGB565(90, 200, 255);
  else if (charging) c = RGB565(140, 140, 150);

  // battery outline + fill
  int x = 88, y = 26, w = 52, h = 24;
  gfx->fillRoundRect(x - 2, y - 2, w + 12, h + 4, 6, BLACK);
  gfx->drawRoundRect(x, y, w, h, 4, WHITE);
  gfx->fillRect(x + w, y + 7, 4, h - 14, WHITE);
  gfx->fillRoundRect(x + 3, y + 3, (w - 6) * pct / 100, h - 6, 2, c);
  if (battIn) drawBolt(x + w / 2 - 5, y + 2, WHITE);

  char s[24];
  gfx->setTextColor(WHITE);
  gfx->setTextSize(2);
  if (charging && lastBattPct < 0) snprintf(s, sizeof s, "USB");
  else snprintf(s, sizeof s, charging ? "%d%%+" : "%d%%", pct);
  gfx->setCursor(120 - strlen(s) * 6, 56); gfx->print(s);
  gfx->setTextSize(1);
  if (battIn) snprintf(s, sizeof s, "CHARGING %.2f V", vFast);
  else if (charging) snprintf(s, sizeof s, "USB - full / off %.2f V", vFast);
  else snprintf(s, sizeof s, "%.2f V", vFast);
  gfx->setCursor(120 - strlen(s) * 3, 76); gfx->print(s);
}

void drawGraph() {
  gfx->fillScreen(BLACK);
  const int x0 = 30, x1 = 210, y0 = 70, y1 = 180;
  const float vLo = 3.3, vHi = 4.3;
  gfx->drawRect(x0, y0, x1 - x0, y1 - y0, RGB565(60, 60, 70));
  for (float v = 3.4; v < 4.25; v += 0.2) {
    int y = y1 - (v - vLo) / (vHi - vLo) * (y1 - y0);
    gfx->drawFastHLine(x0, y, x1 - x0, RGB565(35, 35, 45));
    gfx->setTextColor(RGB565(120, 120, 130)); gfx->setTextSize(1);
    gfx->setCursor(x0 - 24, y - 3); gfx->printf("%.1f", v);
  }
  for (int i = 1; i < histLen; i++) {
    int xa = x0 + (i - 1) * (x1 - x0) / (HIST_N - 1), xb = x0 + i * (x1 - x0) / (HIST_N - 1);
    int ya = y1 - (hist[i - 1] - vLo) / (vHi - vLo) * (y1 - y0);
    int yb = y1 - (hist[i] - vLo) / (vHi - vLo) * (y1 - y0);
    gfx->drawLine(xa, constrain(ya, y0, y1), xb, constrain(yb, y0, y1), RGB565(90, 200, 255));
  }
  gfx->setTextColor(RGB565(150, 150, 160));
  gfx->setCursor(78, 190); gfx->print("last 10 min, 5 s/pt");
  drawBatteryHud();
}

// ---------------------------------------------------------------- main

bool graphMode = false;
bool wasTouched = false;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("reset reason %d (1 power-on, 3 software, 4 panic, ... see esp_reset_reason_t)\n", (int)esp_reset_reason());
  pinMode(LCD_BL, OUTPUT); digitalWrite(LCD_BL, HIGH);
  pinMode(TP_RST, OUTPUT); digitalWrite(TP_RST, LOW); delay(10); digitalWrite(TP_RST, HIGH); delay(50);
  analogReadResolution(12);
  prefs.begin("batt", false);
  savedV = prefs.getFloat("v", 0);
  if (savedV > 0) lastBattPct = batteryPercent(savedV);

  if (!gfx->begin()) Serial.println("display init failed");
  gfx->fillScreen(BLACK);
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  imuBegin();
  ballsInit();
}

void loop() {
  updateBattery();

  bool t = touched();
  if (t && !wasTouched) graphMode = !graphMode;
  wasTouched = t;

  if (graphMode) {
    drawGraph();
  } else {
    float gx, gy;
    imuGravity(gx, gy);
    ballsStep(gx, gy);
    gfx->fillScreen(BLACK);
    for (int i = 0; i < N; i++) gfx->fillCircle(b[i].x, b[i].y, R, b[i].c);
    drawBatteryHud();
  }
  gfx->flush();

  static uint32_t lastLog = 0;
  if (millis() - lastLog > 2000) {
    lastLog = millis();
    Serial.printf("bat %.3f V (slow %.3f)  %d%%  %s | raw %.3f-%.3f | imu ax %.2f ay %.2f az %.2f\n", vFast, vSlow, batteryPercent(vFast), charging ? (vFast < 4.13f ? "charging" : "usb full/off") : "", rawMin, rawMax, dbgAx, dbgAy, dbgAz);
    rawMin = 99; rawMax = 0;
  }
}
