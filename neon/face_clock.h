// Clock: glowing seven-segment time over a synthwave horizon, seconds
// lit round the rim, the odd glitch.
#pragma once

namespace clockface {

uint32_t nextGlitch = 4000;
int glitchFrames = 0;

void drawHorizon(uint32_t t) {
  const int hy = 168;                       // horizon line
  // sun: banded semicircle sitting on the horizon
  for (int i = 0; i < 26; i++) {
    int y = hy - i;
    if (i > 4 && i % 5 < (i < 14 ? 2 : 1)) continue;      // cuts through the sun
    int w = (int)sqrtf(30 * 30 - (float)(i + 4) * (i + 4));
    if (w <= 0) continue;
    gfx->drawFastHLine(120 - w, y, 2 * w, mix(MAGENTA, YELLOW, i * 9));
  }
  glowLine(10, hy, 230, hy, MAGENTA);
  // grid floor, scrolling toward you
  float phase = (t % 1200) / 1200.0f;
  for (int k = 0; k < 7; k++) {
    float f = (k + phase) / 7.0f;            // 0 near horizon .. 1 near you
    int y = hy + (int)(f * f * 72);
    if (y > 240) continue;
    gfx->drawFastHLine(0, y, 240, dim(PURPLE, 60 + f * 160));
  }
  for (int k = -6; k <= 6; k++)
    gfx->drawLine(120 + k * 9, hy, 120 + k * 60, 240, dim(PURPLE, 130));
}

void draw(uint32_t t) {
  gfx->fillScreen(BG);
  drawHorizon(t);

  struct tm tm;
  bool ok = localNow(tm);
  uint16_t c = ok ? CYAN : YELLOW;

  // seconds round the rim
  for (int s = 0; s < 60; s++) {
    float a = (s * 6 - 90) * DEG_TO_RAD;
    int r0 = s % 5 == 0 ? 105 : 109, r1 = 115;
    uint16_t col = !ok ? dim(PURPLE, 70) : s < tm.tm_sec ? MAGENTA : s == tm.tm_sec ? WHITE_ : dim(PURPLE, 70);
    gfx->drawLine(120 + cosf(a) * r0, 120 + sinf(a) * r0, 120 + cosf(a) * r1, 120 + sinf(a) * r1, col);
  }

  // date
  char buf[24];
  static const char *DAY[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char *MON[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  if (ok) snprintf(buf, sizeof buf, "%s %02d %s", DAY[tm.tm_wday], tm.tm_mday, MON[tm.tm_mon]);
  else snprintf(buf, sizeof buf, "NO TIME SYNC");
  glowText(buf, 120, 46, 1, ok ? MAGENTA : YELLOW);

  // HH:MM
  const int w = 34, h = 62, th = 7, y = 64;
  int hh = ok ? tm.tm_hour : -1, mm = ok ? tm.tm_min : -1;
  segDigit(26,  y, hh < 0 ? -1 : hh / 10, w, h, th, c);
  segDigit(66,  y, hh < 0 ? -1 : hh % 10, w, h, th, c);
  segDigit(140, y, mm < 0 ? -1 : mm / 10, w, h, th, c);
  segDigit(180, y, mm < 0 ? -1 : mm % 10, w, h, th, c);
  if (!ok || (t / 500) % 2 == 0) {
    glowCircle(120, y + 18, 3, MAGENTA);
    glowCircle(120, y + 44, 3, MAGENTA);
  }

  batteryBadge(120, 131);
  scanlines();

  // now and then: a glitch
  if (t > nextGlitch) { glitchFrames = 4; nextGlitch = t + 5000 + random(6000); }
  if (glitchFrames > 0) {
    glitchFrames--;
    glitchBand(random(60, 130), random(4, 14), random(-12, 12));
    glitchBand(random(40, 200), random(2, 6), random(-20, 20));
  }
}

}  // namespace clockface
