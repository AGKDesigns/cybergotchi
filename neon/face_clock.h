// Clock and weather: glowing seven-segment time, the date, a big weather
// picture and the temperature. Without weather, a synthwave horizon.
#pragma once

namespace clockface {

uint32_t nextGlitch = 4000;
int glitchFrames = 0;

void drawHorizon(uint32_t t, int hy) {
  for (int i = 0; i < 26; i++) {
    int y = hy - i;
    if (i > 4 && i % 5 < (i < 14 ? 2 : 1)) continue;
    int w = (int)sqrtf(30 * 30 - (float)(i + 4) * (i + 4));
    if (w > 0) gfx->drawFastHLine(120 - w, y, 2 * w, mix(MAGENTA, YELLOW, i * 9));
  }
  glowLine(10, hy, 230, hy, MAGENTA);
  float phase = (t % 1200) / 1200.0f;
  for (int k = 0; k < 7; k++) {
    float f = (k + phase) / 7.0f;
    int y = hy + (int)(f * f * (240 - hy));
    gfx->drawFastHLine(0, y, 240, dim(PURPLE, 60 + f * 160));
  }
  for (int k = -6; k <= 6; k++) gfx->drawLine(120 + k * 9, hy, 120 + k * 60, 240, dim(PURPLE, 130));
}

// ---- weather pictures --------------------------------------------------

void cloud(int x, int y, uint16_t c) {
  for (int pass = 0; pass < 2; pass++) {
    uint16_t cc = pass ? RGB(24, 20, 56) : c;
    int g = pass ? 0 : 2;
    gfx->fillCircle(x - 14, y + 4, 11 + g, cc);
    gfx->fillCircle(x + 2, y - 4, 15 + g, cc);
    gfx->fillCircle(x + 16, y + 5, 10 + g, cc);
    gfx->fillRoundRect(x - 25 - g, y + 2 - g, 52 + 2 * g, 15 + 2 * g, 7, cc);
  }
}

void sun(int x, int y, uint32_t t) {
  for (int i = 0; i < 8; i++) {
    float a = i * 0.785f + t / 2000.0f;
    glowLine(x + cosf(a) * 20, y + sinf(a) * 20, x + cosf(a) * 28, y + sinf(a) * 28, YELLOW);
  }
  glowCircle(x, y, 14, YELLOW);
}

void moon(int x, int y) {
  glowCircle(x, y, 15, dim(YELLOW, 230));
  gfx->fillCircle(x + 7, y - 5, 13, BG);
  for (int i = 0; i < 3; i++) gfx->fillRect(x - 26 + i * 22, y - 18 + i * 9, 2, 2, WHITE_);
}

// WMO codes: 0 clear, 1-3 cloud, 45/48 fog, 51-67 drizzle/rain, 71-77 snow,
// 80-82 showers, 85/86 snow showers, 95+ thunder
void weatherIcon(int x, int y, int code, bool day, uint32_t t) {
  if (code == 0) { if (day) sun(x, y, t); else moon(x, y); return; }
  if (code <= 2) { if (day) sun(x - 10, y - 10, t); else moon(x - 10, y - 10); cloud(x + 4, y + 6, dim(CYAN, 220)); return; }
  if (code == 3) { cloud(x, y, dim(CYAN, 220)); return; }
  if (code == 45 || code == 48) {
    for (int i = 0; i < 4; i++) glowLine(x - 26 + (i % 2) * 6, y - 12 + i * 8, x + 22 + (i % 2) * 6, y - 12 + i * 8, dim(CYAN, 180));
    return;
  }
  bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  cloud(x, y - 6, dim(CYAN, 220));
  for (int i = 0; i < 4; i++) {
    int dx = x - 18 + i * 12, ph = (t / 60 + i * 13) % 20;
    if (snow) glowCircle(dx, y + 16 + ph, 2, WHITE_);
    else glowLine(dx, y + 14 + ph, dx - 3, y + 20 + ph, CYAN);
  }
  if (code >= 95 && (t / 300) % 3 == 0) {
    gfx->fillTriangle(x + 2, y + 6, x - 8, y + 22, x, y + 20, YELLOW);
    gfx->fillTriangle(x, y + 18, x + 8, y + 17, x - 4, y + 34, YELLOW);
  }
}

void degreesText(float v, int x, int y, int size, uint16_t c) {
  char b[8];
  snprintf(b, sizeof b, "%d", (int)lroundf(v));
  glowText(b, x, y, size, c);
  int w = strlen(b) * 6 * size;
  gfx->drawCircle(x + w / 2 + size * 2, y + size, size, c);
  gfx->drawCircle(x + w / 2 + size * 2, y + size, size - 1, c);
}

// ---- face --------------------------------------------------------------

void draw(uint32_t t) {
  gfx->fillScreen(BG);
  bool haveWx = wx.ok && millis() - wx.atMs < 3 * 3600000UL;
  if (!haveWx) drawHorizon(t, 172);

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

  char buf[24];
  static const char *DAY[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char *MON[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  if (ok) snprintf(buf, sizeof buf, "%s %02d %s", DAY[tm.tm_wday], tm.tm_mday, MON[tm.tm_mon]);
  else snprintf(buf, sizeof buf, netBusy ? "SYNCING..." : "NO TIME YET");
  glowText(buf, 120, 30, 1, ok ? MAGENTA : YELLOW);

  // HH:MM
  const int w = 32, h = 58, th = 7, y = haveWx ? 46 : 62;
  int hh = ok ? tm.tm_hour : -1, mm = ok ? tm.tm_min : -1;
  segDigit(30,  y, hh < 0 ? -1 : hh / 10, w, h, th, c);
  segDigit(68,  y, hh < 0 ? -1 : hh % 10, w, h, th, c);
  segDigit(140, y, mm < 0 ? -1 : mm / 10, w, h, th, c);
  segDigit(178, y, mm < 0 ? -1 : mm % 10, w, h, th, c);
  if (!ok || (t / 500) % 2 == 0) {
    glowCircle(120, y + 17, 3, MAGENTA);
    glowCircle(120, y + 41, 3, MAGENTA);
  }

  if (haveWx) {
    weatherIcon(84, 150, wx.code, wx.isDay, t);
    degreesText(wx.temp, 160, 136, 4, wx.temp < 5 ? CYAN : wx.temp > 25 ? RGB(255, 140, 40) : WHITE_);
    snprintf(buf, sizeof buf, "%d / %d", (int)lroundf(wx.tmin), (int)lroundf(wx.tmax));
    textC(buf, 160, 172, 1, dim(CYAN, 200));
    glowLine(40, 192, 200, 192, dim(MAGENTA, 160));
  } else if (strlen(WEATHER_LAT) == 0) {
    textC("SET LOCATION FOR WEATHER", 120, 132, 1, dim(PURPLE, 220));
  }

  batteryBadge(120, 206);
  scanlines();

  if (t > nextGlitch) { glitchFrames = 3; nextGlitch = t + 7000 + random(8000); }
  if (glitchFrames > 0) {
    glitchFrames--;
    glitchBand(random(y, y + h), random(4, 12), random(-10, 10));
  }
}

}  // namespace clockface
