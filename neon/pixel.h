// Drawing the generated sprites (neon/art.h, made by tools/art2c.py).
// Sprites are RGB565 with 0x0000 as transparent.
#pragma once
#include "art.h"

// top-left at (x, y); k dims it (255 = full brightness)
void drawSprite(const Sprite &s, int x, int y, int k = 255) {
  uint16_t *fb = gfx->getFramebuffer();
  for (int r = 0; r < s.h; r++) {
    int yy = y + r;
    if (yy < 0 || yy >= 240) continue;
    const uint16_t *src = s.px + r * s.w;
    uint16_t *dst = fb + yy * 240;
    for (int c = 0; c < s.w; c++) {
      uint16_t v = src[c];
      int xx = x + c;
      if (!v || xx < 0 || xx >= 240) continue;
      dst[xx] = k >= 255 ? v : dim(v, k);
    }
  }
}

// centred on (cx, cy)
void drawSpriteC(const Sprite &s, int cx, int cy, int k = 255) { drawSprite(s, cx - s.w / 2, cy - s.h / 2, k); }

// centred and scaled (nearest neighbour)
void drawSpriteScaled(const Sprite &s, int cx, int cy, float sc, int k = 255) {
  int w = s.w * sc, h = s.h * sc;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  uint16_t *fb = gfx->getFramebuffer();
  for (int r = 0; r < h; r++) {
    int yy = y0 + r;
    if (yy < 0 || yy >= 240) continue;
    const uint16_t *src = s.px + (int)(r / sc) * s.w;
    for (int c = 0; c < w; c++) {
      int xx = x0 + c;
      if (xx < 0 || xx >= 240) continue;
      uint16_t v = src[(int)(c / sc)];
      if (v) fb[yy * 240 + xx] = k >= 255 ? v : dim(v, k);
    }
  }
}
