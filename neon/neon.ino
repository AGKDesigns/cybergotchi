// NEON - Fluffy the cyber cat, for the tamagotchi case.
// Waveshare ESP32-S3-Touch-LCD-1.28, 300 mAh LiPo.
//
// Swipe between FLUFFY, the CLOCK (with weather) and DATA RUN. Swipe up on
// the clock for battery diagnostics.
// The screen dims after a minute with no touch or movement and goes off
// after three; touch it or pick it up to wake it.
//
// WiFi and weather location: neon/secrets.h (copy secrets.example.h).
// Libraries: "GFX Library for Arduino". Board: ESP32S3 Dev Module,
// 16 MB flash, PSRAM on, partition scheme app3M_fat9M_16MB.

#include "hw.h"
#include "neon_gfx.h"
#include "net.h"
#include "pixel.h"
#include "cafe.h"
#include "fluffy.h"
#include "stars.h"
#include "face_clock.h"
#include "game.h"
#include "power_popup.h"
#include "diag.h"

const int NSCREENS = 3;
const char *NAMES[NSCREENS] = {"FLUFFY", "TIME", "DATA RUN"};
int screen = 0;
uint32_t switchedAt = 0;

void drawPager(uint32_t t) {
  uint32_t k = t - switchedAt;
  if (k > 1500) return;
  int a = k < 1000 ? 255 : 255 - (k - 1000) * 255 / 500;
  for (int i = 0; i < NSCREENS; i++)
    gfx->fillCircle(120 + (i - (NSCREENS - 1) / 2.0f) * 12, 232, i == screen ? 3 : 2, dim(i == screen ? CYAN : PURPLE, a));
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
  netBegin();
  fluffy::begin();
  game::begin();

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
  fluffy::tick();              // Fluffy lives on while you look at the clock

  powerUpdate();
  // when Fluffy wakes the screen for something, show Fluffy
  if (fluffy::wantsAttention && blLevel < 255 && screen != 0) { screen = 0; switchedAt = millis(); }
  bool lit = backlightUpdate();
  if (!lit) { delay(50); return; }
  if (blLevel < 255 && (in.down || in.tap)) { in.tap = false; in.swipe = 0; in.swipeV = 0; }   // first touch only wakes it
  if (fluffy::mode == fluffy::PLAYING) activity();                                // tilting counts

  // on the clock, swipe up for battery diagnostics; swipe down or tap to close.
  // While it is open the screen stays on (for up to 10 minutes) so you can watch it.
  if (serialFluffy) { serialFluffy = false; screen = 0; switchedAt = millis(); diag::open = false; activity(); }
  if (serialDiag) { serialDiag = false; screen = 1; if (diag::open) in.swipeV = 1; else in.swipeV = -1; }
  if (screen == 1 && !diag::open && in.swipeV < 0) { diag::open = true; diag::openedAt = millis(); in.tap = false; }
  else if (diag::open && (in.swipeV > 0 || in.tap || in.swipe || millis() - diag::openedAt > 600000)) {
    diag::open = false; in.tap = false; in.swipe = 0;
  }
  if (diag::open) activity();

  // swipe between screens, but not in the middle of feeding, a bath or a game
  if (in.swipe && !(screen == 0 && fluffy::busy())) {
    screen = (screen + (in.swipe < 0 ? 1 : NSCREENS - 1)) % NSCREENS;
    switchedAt = millis();
    prefs.putInt("screen", screen);
    in.tap = false;
  }

  uint32_t t = millis();
  if (screen == 0) {
    if (fluffy::mode == fluffy::PLAYING) stars::draw(t);
    else fluffy::draw(t);
  } else if (screen == 1) {
    if (diag::open) diag::draw(t);
    else clockface::draw(t);
  } else {
    game::draw(t);
    if (game::state == game::PLAY) activity();      // tilting counts
  }
  drawPager(t);
  drawPowerPopup(t);
  gfx->flush();

  uint32_t budget = screen == 1 ? 60 : 33;
  uint32_t took = millis() - frameStart;
  if (took < budget) delay(budget - took);
}
