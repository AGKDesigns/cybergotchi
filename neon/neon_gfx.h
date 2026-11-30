// Neon drawing helpers: palette, glow, seven-segment digits, scanlines, glitch.
#pragma once

#define RGB(r, g, b) RGB565(r, g, b)
const uint16_t BG     = RGB(4, 2, 14);
const uint16_t CYAN   = RGB(0, 240, 255);
const uint16_t MAGENTA= RGB(255, 40, 200);
const uint16_t YELLOW = RGB(255, 220, 40);
const uint16_t PURPLE = RGB(150, 70, 255);
const uint16_t RED    = RGB(255, 50, 80);
const uint16_t GREEN  = RGB(60, 255, 160);
const uint16_t WHITE_ = RGB(255, 255, 255);

// scale a colour toward black, k = 0..255
uint16_t dim(uint16_t c, int k) {
  int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return ((r * k / 255) << 11) | ((g * k / 255) << 5) | (b * k / 255);
}
// mix two colours, k = 0..255 toward b
uint16_t mix(uint16_t a, uint16_t b, int k) {
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return ((ar + (br - ar) * k / 255) << 11) | ((ag + (bg - ag) * k / 255) << 5) | (ab + (bb - ab) * k / 255);
}

void glowCircle(int x, int y, int r, uint16_t c) {
  gfx->fillCircle(x, y, r + 5, dim(c, 22));
  gfx->fillCircle(x, y, r + 3, dim(c, 55));
  gfx->fillCircle(x, y, r + 1, dim(c, 120));
  gfx->fillCircle(x, y, r, c);
  if (r > 2) gfx->fillCircle(x, y, r / 2, mix(c, WHITE_, 140));
}

void glowRing(int x, int y, int r, uint16_t c) {
  gfx->drawCircle(x, y, r + 2, dim(c, 40));
  gfx->drawCircle(x, y, r + 1, dim(c, 110));
  gfx->drawCircle(x, y, r, c);
  gfx->drawCircle(x, y, r - 1, dim(c, 110));
  gfx->drawCircle(x, y, r - 2, dim(c, 40));
}

void glowLine(int x0, int y0, int x1, int y1, uint16_t c) {
  bool steep = abs(y1 - y0) > abs(x1 - x0);
  for (int o = -2; o <= 2; o++) {
    uint16_t cc = o == 0 ? c : dim(c, abs(o) == 1 ? 110 : 40);
    if (steep) gfx->drawLine(x0 + o, y0, x1 + o, y1, cc);
    else gfx->drawLine(x0, y0 + o, x1, y1 + o, cc);
  }
}

// angles in degrees, 0 = 3 o'clock, clockwise
void glowArc(int x, int y, int r, int thick, float a0, float a1, uint16_t c) {
  if (a1 - a0 < 0.5f) return;
  gfx->fillArc(x, y, r + 2, r - thick - 2, a0, a1, dim(c, 45));
  gfx->fillArc(x, y, r, r - thick, a0, a1, c);
}

// text with the built-in 6x8 font, centred on x
void textC(const char *s, int x, int y, int size, uint16_t c) {
  gfx->setTextSize(size);
  gfx->setTextColor(c);
  gfx->setCursor(x - (int)strlen(s) * 3 * size, y);
  gfx->print(s);
}
// same, with a soft halo
void glowText(const char *s, int x, int y, int size, uint16_t c) {
  uint16_t h = dim(c, 70);
  textC(s, x - 1, y, size, h); textC(s, x + 1, y, size, h);
  textC(s, x, y - 1, size, h); textC(s, x, y + 1, size, h);
  textC(s, x, y, size, c);
}

// ---------------------------------------------------------------- 7-seg

//  aaa
// f   b
//  ggg
// e   c
//  ddd
const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

static void segRect(int x, int y, int w, int h, bool on, uint16_t c) {
  if (!on) { gfx->fillRoundRect(x, y, w, h, 2, dim(c, 18)); return; }
  gfx->fillRoundRect(x - 3, y - 3, w + 6, h + 6, 4, dim(c, 35));
  gfx->fillRoundRect(x - 1, y - 1, w + 2, h + 2, 3, dim(c, 110));
  gfx->fillRoundRect(x, y, w, h, 2, c);
  if (w > h) gfx->drawFastHLine(x + 2, y + h / 2, w - 4, mix(c, WHITE_, 150));
  else gfx->drawFastVLine(x + w / 2, y + 2, h - 4, mix(c, WHITE_, 150));
}

// digit cell w x h, segment thickness t
void segDigit(int x, int y, int d, int w, int h, int t, uint16_t c) {
  uint8_t m = d >= 0 && d <= 9 ? SEG[d] : 0x40;   // anything else: a dash
  int hh = h / 2;
  segRect(x + t, y, w - 2 * t, t, m & 0x01, c);                       // a
  segRect(x + w - t, y + t, t, hh - t - 1, m & 0x02, c);              // b
  segRect(x + w - t, y + hh + 1, t, hh - t - 1, m & 0x04, c);         // c
  segRect(x + t, y + h - t, w - 2 * t, t, m & 0x08, c);               // d
  segRect(x, y + hh + 1, t, hh - t - 1, m & 0x10, c);                 // e
  segRect(x, y + t, t, hh - t - 1, m & 0x20, c);                      // f
  segRect(x + t, y + hh - t / 2, w - 2 * t, t, m & 0x40, c);          // g
}

// ---------------------------------------------------------------- post FX

// darken every third row: CRT scanlines
void scanlines() {
  uint16_t *fb = gfx->getFramebuffer();
  for (int y = 0; y < 240; y += 3) {
    uint16_t *row = fb + y * 240;
    for (int x = 0; x < 240; x++) row[x] = (row[x] >> 1) & 0x7BEF;
  }
}

// shift a horizontal band sideways, for a moment of glitch
void glitchBand(int y0, int h, int dx) {
  uint16_t *fb = gfx->getFramebuffer();
  for (int y = max(0, y0); y < min(240, y0 + h); y++) {
    uint16_t *row = fb + y * 240;
    if (dx > 0) memmove(row + dx, row, (240 - dx) * 2);
    else memmove(row, row - dx, (240 + dx) * 2);
  }
}

void boltIcon(int x, int y, uint16_t c) {
  gfx->fillTriangle(x + 4, y, x, y + 7, x + 4, y + 6, c);
  gfx->fillTriangle(x + 3, y + 6, x + 7, y + 5, x + 2, y + 13, c);
}

// small battery readout, centred at x
void batteryBadge(int x, int y) {
  int p = battPct();
  uint16_t c = battCharging() ? CYAN : p > 40 ? GREEN : p > 15 ? YELLOW : RED;
  gfx->drawRoundRect(x - 13, y, 22, 10, 2, dim(c, 200));
  gfx->fillRect(x + 9, y + 3, 2, 4, dim(c, 200));
  gfx->fillRect(x - 11, y + 2, 18 * p / 100, 6, c);
  if (battCharging()) boltIcon(x - 6, y - 2, WHITE_);
}
