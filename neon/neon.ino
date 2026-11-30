// NEON - firmware for the tamagotchi case.
// Waveshare ESP32-S3-Touch-LCD-1.28, 300 mAh LiPo.
//
// Swipe left / right between: PET, CLOCK, HUD, GAME.
// The screen dims after 45 s with no touch or movement and goes off at 2 min;
// touch it or pick it up to wake it.
//
// Clock: put your WiFi in secrets.h, or send "T<unix seconds>" over serial.
//
// Libraries: "GFX Library for Arduino". Board: ESP32S3 Dev Module.

#include "hw.h"
#include "neon_gfx.h"
#include "face_clock.h"
#include "face_hud.h"
#include "game.h"
#include "pet.h"

const int NSCREENS = 4;
const char *NAMES[NSCREENS] = {"BYTE", "TIME", "SYS", "DATA RUN"};
int screen = 0;
uint32_t switchedAt = 0;

void drawScreen(int s, uint32_t t) {
  switch (s) {
    case 0: pet::draw(t); break;
    case 1: clockface::draw(t); break;
    case 2: hudface::draw(t); break;
    case 3: game::draw(t); break;
  }
}

// page dots and the screen's name, for a moment after switching
void drawPager(uint32_t t) {
  uint32_t k = t - switchedAt;
  if (k > 1500) return;
  int a = k < 1000 ? 255 : 255 - (k - 1000) * 255 / 500;
  for (int i = 0; i < NSCREENS; i++)
    gfx->fillCircle(120 + (i - 1.5f) * 12, 230, i == screen ? 3 : 2, dim(i == screen ? CYAN : PURPLE, a));
  glowText(NAMES[screen], 120, 214, 1, dim(MAGENTA, a));
}

void setup() {
  Serial.begin(115200);
  pinMode(LCD_BL, OUTPUT);
  analogWrite(LCD_BL, 255);
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  prefs.begin("neon", false);

  if (!gfx->begin(80000000)) Serial.println("display init failed");
  gfx->fillScreen(BG);
  touchBegin();
  imuBegin();
  batteryBegin();
  clockBegin();
  game::begin();
  pet::begin();

  // a stored time is better than nothing, but it is marked as not synced
  uint32_t saved = prefs.getULong("t", 0);
  if (saved > 1700000000) { struct timeval tv = {(time_t)saved, 0}; settimeofday(&tv, nullptr); }

  screen = prefs.getInt("screen", 0);
  if (screen < 0 || screen >= NSCREENS) screen = 0;
  switchedAt = millis();
  activity();
}

void loop() {
  uint32_t frameStart = millis();
  touchUpdate();
  imuUpdate();
  batteryUpdate();
  clockUpdate();
  pet::tick();                 // BYTE lives on even when you are on another screen

  bool lit = backlightUpdate();
  if (!lit) { delay(50); return; }       // screen off: skip drawing
  if (blLevel < 255 && (in.down || in.tap)) { in.tap = false; in.swipe = 0; }   // first touch only wakes it

  if (in.swipe) {
    screen = (screen + (in.swipe < 0 ? 1 : NSCREENS - 1)) % NSCREENS;
    switchedAt = millis();
    prefs.putInt("screen", screen);
    in.tap = false;
  }

  uint32_t t = millis();
  drawScreen(screen, t);
  drawPager(t);
  gfx->flush();

  // ~30 fps, a little slower on the clock to save battery
  uint32_t budget = screen == 1 ? 60 : 33;
  uint32_t took = millis() - frameStart;
  if (took < budget) delay(budget - took);
}
