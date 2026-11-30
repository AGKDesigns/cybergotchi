// Battery diagnostics: swipe up on the clock to open, swipe down or tap to
// close. The voltage is measured; USB and CHARGING are guesses made from how
// the voltage moves (the board has no charge-status pin), so this page shows
// which rule made each guess.
#pragma once

namespace diag {

bool open = false;
uint32_t openedAt = 0;

const char *stName(uint8_t st) { return st == 0 ? "BATTERY" : st == 1 ? "CHARGING" : "USB IDLE"; }
uint16_t stColour(uint8_t st) { return st == 0 ? CYAN : st == 1 ? GREEN : YELLOW; }

void ago(char *b, size_t n, uint32_t ms) {
  uint32_t s = (millis() - ms) / 1000;
  if (s < 60) snprintf(b, n, "%lus", s);
  else if (s < 3600) snprintf(b, n, "%lum", s / 60);
  else snprintf(b, n, "%luh%02lum", s / 3600, (s / 60) % 60);
}

const char *resetName() {
  static const char *N[] = {"?", "POWER ON", "PIN", "SOFTWARE", "CRASH", "INT WDT", "TASK WDT",
                            "WDT", "DEEPSLEEP", "BROWNOUT", "SDIO", "USB", "JTAG"};
  int r = (int)esp_reset_reason();
  return r >= 0 && r < 13 ? N[r] : "?";
}

void graph(int x0, int y0, int w, int h) {
  gfx->drawRect(x0 - 1, y0 - 1, w + 2, h + 2, dim(PURPLE, 120));
  if (longN < 2) { textC("graph fills in over 30 min", x0 + w / 2, y0 + h / 2 - 4, 1, dim(WHITE_, 140)); return; }
  float lo = 9, hi = 0;
  for (int i = 0; i < longN; i++) { float v = longHist[(longIdx - longN + i + 180) % 180].v; lo = min(lo, v); hi = max(hi, v); }
  if (hi - lo < 0.05f) { float m = (hi + lo) / 2; lo = m - 0.025f; hi = m + 0.025f; }
  int px = -1, py = 0;
  for (int i = 0; i < longN; i++) {
    const LongPt &p = longHist[(longIdx - longN + i + 180) % 180];
    int x = x0 + w - 1 - (longN - 1 - i) * w / 180;       // right edge is now
    int y = y0 + h - 1 - (int)((p.v - lo) / (hi - lo) * (h - 1));
    if (px >= 0) gfx->drawLine(px, py, x, y, stColour(p.st));
    px = x; py = y;
  }
  char b[12];
  snprintf(b, sizeof b, "%.2f", hi); gfx->setTextColor(dim(WHITE_, 150)); gfx->setTextSize(1);
  gfx->setCursor(x0 - 26, y0 - 3); gfx->print(b);
  snprintf(b, sizeof b, "%.2f", lo);
  gfx->setCursor(x0 - 26, y0 + h - 5); gfx->print(b);
  textC("-30m", x0 + 10, y0 + h + 3, 1, dim(WHITE_, 120));
  textC("now", x0 + w - 8, y0 + h + 3, 1, dim(WHITE_, 120));
}

void draw(uint32_t t) {
  gfx->fillScreen(BG);
  char b[40], a[12];
  uint8_t st = battState();

  textC("BATTERY DIAGNOSTICS", 120, 14, 1, MAGENTA);
  snprintf(b, sizeof b, "%.3fV", vFast);
  glowText(b, 120, 26, 3, stColour(st));
  glowText(stName(st), 120, 54, 2, stColour(st));
  ago(a, sizeof a, usbWhyMs);
  snprintf(b, sizeof b, "guess: %s %s", usbWhy, a);
  textC(b, 120, 74, 1, dim(WHITE_, 200));

  int y = 88;
  snprintf(b, sizeof b, "raw %.3fV  noise %dmV", vRaw, (int)lroundf(vNoise * 1000));
  textC(b, 120, y, 1, WHITE_); y += 11;
  snprintf(b, sizeof b, "avg %.3fV  diff %+dmV", vSlow, (int)lroundf((vFast - vSlow) * 1000));
  textC(b, 120, y, 1, WHITE_); y += 11;
  snprintf(b, sizeof b, "saved %.3fV  shown %d%%", savedV, battPct());
  textC(b, 120, y, 1, WHITE_); y += 11;
  uint32_t up = millis() / 1000;
  snprintf(b, sizeof b, "up %luh%02lum  reset %s", up / 3600, (up / 60) % 60, resetName());
  textC(b, 120, y, 1, dim(WHITE_, 170));

  graph(48, 138, 160, 40);

  // the last few changes, newest first
  y = 192;
  if (powerLogN == 0) textC("no changes logged yet", 120, y, 1, dim(WHITE_, 140));
  for (int i = 0; i < powerLogN && i < 3; i++) {
    const PowerEvent &e = powerLog[i];
    ago(a, sizeof a, e.ms);
    snprintf(b, sizeof b, "%s %s %.2f", a, stName(e.st), e.v);
    textC(b, 120, y, 1, dim(stColour(e.st), i == 0 ? 255 : 170));
    y += 10;
    if (i == 0) { textC(e.why, 120, y, 1, dim(WHITE_, 140)); y += 10; }
  }
  scanlines();
}

}  // namespace diag
