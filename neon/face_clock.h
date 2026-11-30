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

// WMO codes: 0 clear, 1-2 some cloud, 3 overcast, 45/48 fog, 51-67 rain,
// 71-77 snow, 80-82 showers, 85/86 snow showers, 95+ thunder
const Sprite &weatherSprite(int code, bool day) {
  if (code == 0) return day ? WX_SUN : WX_NIGHT;
  if (code <= 2) return day ? WX_PARTLY : WX_NIGHT;
  if (code == 3) return WX_CLOUDY;
  if (code == 45 || code == 48) return WX_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WX_SNOW;
  if (code >= 95) return WX_STORM;
  return WX_RAIN;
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
  glowText(buf, 120, 36, 2, ok ? MAGENTA : YELLOW);

  // 12-hour time, kept inside the seconds ring: 3:05 or 10:05, with AM/PM
  // tucked under the colon
  const int w = 30, h = 54, th = 7, y = haveWx ? 58 : 68;
  int hh = -1, mm = -1;
  if (ok) { hh = tm.tm_hour % 12; if (hh == 0) hh = 12; mm = tm.tm_min; }
  bool two = hh >= 10 || hh < 0;
  int cx = two ? 120 : 103;                       // centre of the colon gap
  if (two) segDigit(cx - 80, y, hh < 0 ? -1 : hh / 10, w, h, th, c);
  segDigit(cx - 46, y, hh < 0 ? -1 : hh % 10, w, h, th, c);
  segDigit(cx + 16, y, mm < 0 ? -1 : mm / 10, w, h, th, c);
  segDigit(cx + 50, y, mm < 0 ? -1 : mm % 10, w, h, th, c);
  if (!ok || (t / 500) % 2 == 0) {
    glowCircle(cx, y + 12, 3, MAGENTA);
    glowCircle(cx, y + 28, 3, MAGENTA);
  }
  if (ok) textC(tm.tm_hour < 12 ? "AM" : "PM", cx, y + 39, 2, dim(MAGENTA, 230));

  if (haveWx) {
    const Sprite &ws = weatherSprite(wx.code, wx.isDay);
    drawSpriteC(ws, 82, 154 + (int)(sinf(t / 600.0f) * 2));
    degreesText(wx.temp, 160, 136, 4, wx.temp < 5 ? CYAN : wx.temp > 25 ? RGB(255, 140, 40) : WHITE_);
    snprintf(buf, sizeof buf, "%d / %d", (int)lroundf(wx.tmin), (int)lroundf(wx.tmax));
    textC(buf, 160, 174, 2, dim(CYAN, 220));
    glowLine(40, 192, 200, 192, dim(MAGENTA, 160));
  } else if (strlen(WEATHER_LAT) == 0) {
    textC("SET LOCATION FOR WEATHER", 120, 132, 1, dim(PURPLE, 220));
  }

  batteryBadge(120, 206);
  {   // small power readout under the battery, for grown-ups
    char pb[20];
    snprintf(pb, sizeof pb, "%.2fV %s", vFast, battCharging() ? "CHG" : onUsb ? "USB" : "BAT");
    textC(pb, 120, 220, 1, dim(WHITE_, 170));
  }
  scanlines();

  if (t > nextGlitch) { glitchFrames = 3; nextGlitch = t + 7000 + random(8000); }
  if (glitchFrames > 0) {
    glitchFrames--;
    glitchBand(random(y, y + h), random(4, 12), random(-10, 10));
  }
}

}  // namespace clockface
