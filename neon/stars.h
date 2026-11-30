// Catch the stars: tilt to move Fluffy, catch falling stars. 25 seconds,
// no way to lose - just a happy count at the end.
#pragma once

namespace stars {

const uint32_t LENGTH = 25000;
struct S { float x, y, v; bool alive; };
S st[8];
float catX = 120;
int caught = 0;
uint32_t startAt = 0, nextStar = 0, doneAt = 0;
bool running = false;

void start() {
  running = true; caught = 0; doneAt = 0;
  startAt = millis(); nextStar = startAt + 600;
  catX = 120;
  for (auto &s : st) s.alive = false;
}

void draw(uint32_t t) {
  if (!running) start();
  const int catY = 150, s = 3;           // Fluffy at 72 x 57
  bool over = t - startAt > LENGTH;

  if (!over) {
    catX += gravX * 6;
    catX = constrain(catX, 50.0f, 190.0f);
    if (t > nextStar) {
      for (auto &x : st) if (!x.alive) { x = {(float)random(45, 195), 30, 1.0f + random(0, 8) / 10.0f, true}; break; }
      nextStar = t + 700 + random(700);
    }
  }
  gfx->fillScreen(BG);
  fluffy::drawCity(t, false);
  for (auto &x : st) {
    if (!x.alive) continue;
    x.y += x.v;
    if (fabsf(x.x - catX) < 34 && x.y > catY - 6 && x.y < catY + 24) {
      x.alive = false; caught++;
      fluffy::happyUntil = t + 700;
      for (int i = 0; i < 6; i++) fluffy::spawn(x.x, x.y, fluffy::rnd(-2, 2), fluffy::rnd(-2, 0), 25, 3);
      continue;
    }
    if (x.y > 200) { x.alive = false; continue; }
    drawIcon(ICON(ICON_STAR), x.x, x.y, 3);
  }
  Face f = t < fluffy::happyUntil ? Face{EYE_HAPPY, MOUTH_BIG, true} : Face{EYE_OPEN, MOUTH_SMILE, true};
  drawFluffy(catX, catY, s, f, 100);
  fluffy::drawParts();

  char b[16];
  drawIcon(ICON(ICON_STAR), 104, 30, 2);
  snprintf(b, sizeof b, "%d", caught);
  glowText(b, 132, 24, 2, YELLOW);
  // time left as an arc round the edge
  if (!over) glowArc(120, 120, 116, 5, 270, 270 + 360.0f * (1 - (t - startAt) / (float)LENGTH), CYAN);

  if (over) {
    if (!doneAt) doneAt = t;
    uint16_t *fb = gfx->getFramebuffer();
    for (int i = 0; i < 240 * 240; i++) fb[i] = (fb[i] >> 1) & 0x7BEF;
    glowText("YAY!", 120, 84, 4, MAGENTA);
    for (int i = 0; i < min(caught, 10); i++) drawIcon(ICON(ICON_STAR), 120 + (i - min(caught, 10) / 2.0f + 0.5f) * 18, 130, 2);
    snprintf(b, sizeof b, "%d STARS", caught);
    glowText(b, 120, 150, 2, YELLOW);
    if (t - doneAt > 3500 || (in.tap && t - doneAt > 1000)) {
      running = false;
      fluffy::playDone(caught);
    }
  }
  scanlines();
}

}  // namespace stars

void fluffy::playDone(int caught) {
  fun = clamp100(fun + 15 + caught * 2);
  energy = clamp100(energy - 6);
  food = clamp100(food - 3);
  setMode(NORMAL);
  happyUntil = millis() + 3000;
  save();
}
