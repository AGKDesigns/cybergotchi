// The cat cafe: Fluffy's second home. Warm and cosy: amber, orange, cream,
// wood, with a little sage, teal and berry.
//
// Until the art exists (art/raw/cafe.png and cafe_icons.png, see
// art/PROMPTS.md) the room and the two travel icons are drawn here in code.
// Once tools/art2c.py has converted them, art.h defines HAVE_BG_CAFE /
// HAVE_CAFE_ICONS and the pictures are used instead.
#pragma once

namespace cafe {

// palette
const uint16_t WALL_TOP = RGB(52, 20, 28), WALL_LOW = RGB(132, 54, 30);
const uint16_t AMBER = RGB(255, 176, 70), ORANGE = RGB(255, 122, 47), CREAM = RGB(255, 230, 190);
const uint16_t WOOD = RGB(112, 58, 30), WOOD_DK = RGB(80, 38, 20), WOOD_LT = RGB(176, 96, 48);
const uint16_t SAGE = RGB(122, 180, 112), TEAL = RGB(56, 160, 150), BERRY = RGB(226, 86, 122);
const uint16_t PLUM = RGB(70, 28, 56);

void plant(int x, int y) {              // pot base at (x, y)
  gfx->fillRect(x - 6, y - 9, 12, 9, ORANGE);
  gfx->fillRect(x - 7, y - 10, 14, 3, WOOD_LT);
  gfx->fillCircle(x - 5, y - 15, 5, SAGE);
  gfx->fillCircle(x + 5, y - 16, 5, dim(SAGE, 200));
  gfx->fillCircle(x, y - 21, 5, SAGE);
}

void mug(int x, int y, uint16_t c) {    // base at (x, y)
  gfx->fillRect(x - 5, y - 10, 10, 10, c);
  gfx->drawCircle(x + 6, y - 5, 3, c);
  gfx->drawFastHLine(x - 5, y - 10, 10, CREAM);
}

#ifndef HAVE_BG_CAFE
void drawRoom(uint32_t t) {
  // wall, dark at the top to warm at the bottom
  for (int y = 0; y < 170; y++) gfx->drawFastHLine(0, y, 240, mix(WALL_TOP, WALL_LOW, y * 255 / 170));

  // big window with a sunset and a little town
  const int wx = 46, wy = 40, ww = 148, wh = 74;
  for (int y = 0; y < wh; y++) {
    int k = y * 255 / wh;
    uint16_t c = k < 128 ? mix(PLUM, BERRY, k * 2) : mix(BERRY, AMBER, (k - 128) * 2);
    gfx->drawFastHLine(wx, wy + y, ww, c);
  }
  gfx->fillCircle(150, wy + wh - 16, 13, RGB(255, 214, 120));     // low sun
  static const uint8_t TOWN[][2] = {{0, 14}, {12, 22}, {22, 10}, {34, 28}, {46, 16}, {60, 24},
                                    {74, 12}, {86, 30}, {100, 18}, {114, 26}, {128, 14}, {138, 20}};
  for (int i = 0; i < 12; i++) {
    int x = wx + TOWN[i][0], h = TOWN[i][1], w = i < 11 ? TOWN[i + 1][0] - TOWN[i][0] : ww - TOWN[i][0];
    gfx->fillRect(x, wy + wh - h, w - 1, h, RGB(60, 34, 60));
    if (h > 18) gfx->fillRect(x + 3, wy + wh - h + 5, 2, 2, AMBER);   // a lit window
  }
  gfx->drawRect(wx - 3, wy - 3, ww + 6, wh + 6, CREAM);
  gfx->drawRect(wx - 2, wy - 2, ww + 4, wh + 4, CREAM);
  gfx->fillRect(wx + ww / 2 - 1, wy, 3, wh, CREAM);                 // the frame's cross
  gfx->fillRect(wx, wy + wh / 2 - 1, ww, 2, CREAM);
  gfx->fillRect(wx - 6, wy + wh + 3, ww + 12, 4, WOOD_LT);          // sill

  // string lights sagging across the top, gently twinkling
  for (int i = 0; i <= 12; i++) {
    float f = i / 12.0f;
    int x = 26 + f * 188, y = 24 + (int)(sinf(f * PI) * 10);
    if (i < 12) {
      float g = (i + 1) / 12.0f;
      gfx->drawLine(x, y, 26 + g * 188, 24 + (int)(sinf(g * PI) * 10), WOOD_DK);
    }
    uint16_t bulb = i % 3 == 0 ? AMBER : i % 3 == 1 ? BERRY : TEAL;
    bool on = ((t / 700) + i) % 5 != 0;
    if (on) gfx->fillCircle(x, y + 3, 4, dim(bulb, 70));
    gfx->fillCircle(x, y + 3, 2, on ? bulb : dim(bulb, 120));
  }

  // shelves either side: plants and mugs
  gfx->fillRect(8, 134, 44, 4, WOOD_LT);
  plant(22, 134); mug(40, 134, BERRY);
  gfx->fillRect(188, 134, 44, 4, WOOD_LT);
  mug(198, 134, TEAL); mug(214, 134, AMBER);
  for (int i = 0; i < 3; i++) {                                     // steam
    int sy = 120 - ((t / 90 + i * 7) % 20);
    gfx->drawPixel(198 + (int)(sinf((sy + t / 200.0f) * 0.5f) * 2), sy, dim(CREAM, 160 - (120 - sy) * 6));
  }

  // wooden floor with planks, and a round rug under Fluffy
  for (int y = 170; y < 240; y++) gfx->drawFastHLine(0, y, 240, y % 14 == 0 ? WOOD_DK : WOOD);
  for (int r = 0; r < 5; r++)
    for (int x = (r * 37) % 60; x < 240; x += 60) gfx->drawFastVLine(x, 171 + r * 14, 13, WOOD_DK);
  gfx->drawFastHLine(0, 170, 240, WOOD_LT);
  gfx->fillEllipse(120, 186, 76, 14, BERRY);
  gfx->fillEllipse(120, 186, 66, 10, RGB(244, 140, 120));
  gfx->drawEllipse(120, 186, 72, 12, CREAM);
}
#endif

void draw(uint32_t t) {
#ifdef HAVE_BG_CAFE
  drawSprite(BG_CAFE, 0, 0);
#else
  drawRoom(t);
#endif
}

// travel icons, about 30 px across: a mug ("go to the cafe") and a house ("go home")
void iconCup(int cx, int cy) {
#ifdef HAVE_CAFE_ICONS
  drawSpriteScaled(IC_CUP_L, cx, cy, 0.62f);
#else
  gfx->fillRoundRect(cx - 9, cy - 6, 15, 15, 3, CREAM);
  gfx->fillRect(cx - 7, cy - 4, 11, 3, WOOD);                        // coffee
  gfx->drawCircle(cx + 7, cy + 1, 4, CREAM);
  gfx->drawCircle(cx + 7, cy + 1, 3, CREAM);
  gfx->fillRect(cx - 7, cy + 2, 11, 2, BERRY);                       // stripe
  gfx->drawFastVLine(cx - 4, cy - 13, 4, dim(CREAM, 170));          // steam
  gfx->drawFastVLine(cx + 1, cy - 14, 5, dim(CREAM, 170));
#endif
}

void iconHouse(int cx, int cy) {
#ifdef HAVE_CAFE_ICONS
  drawSpriteScaled(IC_HOUSE_L, cx, cy, 0.62f);
#else
  gfx->fillTriangle(cx - 13, cy - 1, cx + 13, cy - 1, cx, cy - 13, ORANGE);
  gfx->fillRect(cx - 9, cy - 1, 18, 12, CREAM);
  gfx->fillRect(cx - 3, cy + 3, 6, 8, WOOD);                         // door
  gfx->fillRect(cx + 4, cy + 1, 3, 3, AMBER);                        // window
#endif
}

}  // namespace cafe
