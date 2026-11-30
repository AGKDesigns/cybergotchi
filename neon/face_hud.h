// System HUD: radar sweep, battery arc, tilt bubble, readouts.
#pragma once

namespace hudface {

struct Blip { float a, r; uint32_t born; };
Blip blips[6];
int nBlips = 0;

void draw(uint32_t t) {
  gfx->fillScreen(BG);
  const int cx = 120, cy = 120;

  // range rings and cross
  for (int r = 30; r <= 90; r += 30) gfx->drawCircle(cx, cy, r, dim(GREEN, 55));
  gfx->drawFastHLine(cx - 90, cy, 180, dim(GREEN, 40));
  gfx->drawFastVLine(cx, cy - 90, 180, dim(GREEN, 40));

  // sweep with a fading tail
  float sweep = fmodf(t / 12.0f, 360.0f);
  for (int i = 0; i < 30; i++) {
    float a = (sweep - i * 1.6f) * DEG_TO_RAD;
    gfx->drawLine(cx, cy, cx + cosf(a) * 90, cy + sinf(a) * 90, dim(GREEN, 220 - i * 7));
  }
  // blips appear where the sweep passes, then fade
  if (random(100) < 3 && nBlips < 6) blips[nBlips++] = {sweep, (float)random(20, 85), t};
  for (int i = 0; i < nBlips; i++) {
    uint32_t age = t - blips[i].born;
    if (age > 3000) { blips[i] = blips[--nBlips]; i--; continue; }
    float a = blips[i].a * DEG_TO_RAD;
    glowCircle(cx + cosf(a) * blips[i].r, cy + sinf(a) * blips[i].r, 2, dim(GREEN, 255 - age * 255 / 3000));
  }

  // tilt bubble: where "down" is
  int bx = cx + constrain(gravX, -1.0f, 1.0f) * 60;
  int by = cy + constrain(gravY, -1.0f, 1.0f) * 60;
  glowCircle(bx, by, 5, MAGENTA);

  // battery: arc on the right, 135 degrees of travel
  int p = battPct();
  uint16_t bc = battCharging() ? CYAN : p > 40 ? GREEN : p > 15 ? YELLOW : RED;
  gfx->fillArc(cx, cy, 116, 108, -60, 75, dim(bc, 40));
  glowArc(cx, cy, 116, 8, 75 - 135 * p / 100.0f, 75, bc);
  // seconds: arc on the left
  struct tm tm; bool ok = localNow(tm);
  float s = ok ? tm.tm_sec + (t % 1000) / 1000.0f : (t % 60000) / 1000.0f;
  gfx->fillArc(cx, cy, 116, 110, 105, 240, dim(MAGENTA, 40));
  glowArc(cx, cy, 116, 6, 105, 105 + 135 * s / 60.0f, MAGENTA);

  // readouts
  char b[24];
  gfx->fillRect(70, 150, 100, 46, BG);
  gfx->drawRect(70, 150, 100, 46, dim(CYAN, 120));
  snprintf(b, sizeof b, "PWR %3d%% %s", p, battCharging() ? "CHG" : onUsb ? "USB" : "BAT");
  textC(b, 120, 155, 1, bc);
  snprintf(b, sizeof b, "%.2fV %2.0fC", vFast, temperatureRead());
  textC(b, 120, 167, 1, CYAN);
  uint32_t up = t / 1000;
  snprintf(b, sizeof b, "UP %02lu:%02lu:%02lu", up / 3600, (up / 60) % 60, up % 60);
  textC(b, 120, 179, 1, dim(CYAN, 200));
  glowText("SYS//NEON", 120, 38, 1, MAGENTA);
  scanlines();
}

}  // namespace hudface
