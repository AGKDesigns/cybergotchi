// Fluffy the cat.
//
// For small hands: pat Fluffy by touching or stroking it. One big paw button
// opens three big choices: FOOD, PLAY, BATH. The moon puts Fluffy to bed.
// When Fluffy wants something, the thing appears in a thought bubble.
// Fluffy never dies; ignored, it just gets sad until someone cares.
// While the board is switched off, Fluffy is frozen.
#pragma once

namespace fluffy {

// ---- tuning ------------------------------------------------------------
const int BED_H = 19, BED_M = 30;          // bedtime
const int WAKE_H = 7, WAKE_M = 0;          // morning
const float FOOD_PER_MIN = 0.45f, FUN_PER_MIN = 0.5f, ENERGY_PER_MIN = 0.3f;

// ---- state -------------------------------------------------------------
float food = 70, fun = 70, energy = 80, clean = 100;
enum Mode { NORMAL, MENU, EATING, BATH, SLEEPING, PLAYING };
Mode mode = NORMAL;
uint32_t modeAt = 0, lastTick = 0, lastSave = 0, nextBlink = 0, nextMess = 0, lovedUntil = 0, happyUntil = 0;
bool nightWoken = false;
uint32_t nightWokenAt = 0;

// layout
const int CAT_CX = 120, CAT_TOP = 72, CAT_S = 5;   // 120 x 95 on screen
const int PAW_X = 120, PAW_Y = 206, PAW_R = 24;
const int MOON_X = 58, MOON_Y = 62, MOON_R = 20;
const int MENU_Y = 118, MENU_R = 32;
const int MENU_X[3] = {50, 120, 190};

struct P { float x, y, vx, vy; int life; uint8_t kind; };   // 0 heart 1 bubble 2 z 3 sparkle 4 crumb
P parts[40]; int nParts = 0;
void spawn(float x, float y, float vx, float vy, int life, uint8_t kind) {
  if (nParts < 40) parts[nParts++] = {x, y, vx, vy, life, kind};
}
float rnd(float a, float b) { return a + (b - a) * random(1000) / 1000.0f; }
float clamp100(float v) { return v < 0 ? 0 : v > 100 ? 100 : v; }

void save() {
  prefs.putFloat("ff", food); prefs.putFloat("fu", fun);
  prefs.putFloat("fe", energy); prefs.putFloat("fc", clean);
  lastSave = millis();
}
void begin() {
  food = prefs.getFloat("ff", 70); fun = prefs.getFloat("fu", 70);
  energy = prefs.getFloat("fe", 80); clean = prefs.getFloat("fc", 100);
  nextMess = millis() + 15 * 60000UL + random(20 * 60000UL);
}
void setMode(Mode m) { mode = m; modeAt = millis(); }
bool busy() { return mode == MENU || mode == BATH || mode == PLAYING || mode == EATING; }

// 0..4 hearts for how Fluffy is doing overall
int hearts() { return (int)((food + fun + energy + clean) / 4 / 100 * 4 + 0.5f); }

bool isNight() {
  struct tm t;
  if (!localNow(t)) return false;
  int m = t.tm_hour * 60 + t.tm_min;
  return m >= BED_H * 60 + BED_M || m < WAKE_H * 60 + WAKE_M;
}

// what Fluffy is asking for, or 0
enum Need { NONE, N_FOOD, N_PLAY, N_BATH, N_SLEEP };
Need need() {
  if (mode != NORMAL) return NONE;
  if (energy < 25) return N_SLEEP;
  if (food < 35) return N_FOOD;
  if (clean < 45) return N_BATH;
  if (fun < 35) return N_PLAY;
  return NONE;
}

// ---- time passing ------------------------------------------------------
void tick() {
  uint32_t now = millis();
  if (lastTick == 0) lastTick = now;
  float dt = (now - lastTick) / 60000.0f;
  lastTick = now;

  if (mode == SLEEPING) {
    energy = clamp100(energy + 3.0f * dt);
    food = clamp100(food - 0.1f * dt);
    // morning (or a nap that is done): wake up
    if (!isNight() && energy >= 100) { setMode(NORMAL); happyUntil = now + 3000; }
  } else if (mode != PLAYING) {
    food = clamp100(food - FOOD_PER_MIN * dt);
    energy = clamp100(energy - ENERGY_PER_MIN * dt);
    fun = clamp100(fun - (food < 25 ? 1.0f : FUN_PER_MIN) * dt);
  }
  // now and then Fluffy finds some mud
  if (now > nextMess && mode == NORMAL) {
    clean = clamp100(clean - 45);
    nextMess = now + 20 * 60000UL + random(25 * 60000UL);
  }
  // bedtime: if left alone at night, Fluffy goes to sleep
  if (isNight() && mode == NORMAL) {
    if (!nightWoken || now - nightWokenAt > 60000) { setMode(SLEEPING); nightWoken = false; }
  }
  if (mode == EATING && now - modeAt > 2600) { setMode(NORMAL); happyUntil = now + 2500; }
  if (mode == MENU && now - modeAt > 8000) setMode(NORMAL);
  if (now - lastSave > 30000) save();
}

// ---- actions -----------------------------------------------------------
void feed() {
  setMode(EATING);
  food = clamp100(food + 35); fun = clamp100(fun + 5);
  save();
}
void startBath() { setMode(BATH); }
void sleepNow() { setMode(SLEEPING); save(); }
void wake() {
  setMode(NORMAL);
  if (isNight()) { nightWoken = true; nightWokenAt = millis(); }
}
void pat(int x, int y, bool burst) {
  lovedUntil = millis() + 900;
  fun = clamp100(fun + (burst ? 3 : 0.4f));
  if (burst || random(100) < 20) spawn(x, y, rnd(-0.8f, 0.8f), rnd(-2.2f, -1.2f), 45, 0);
}
bool onCat(int x, int y) { return abs(x - CAT_CX) < 62 && y > CAT_TOP - 5 && y < CAT_TOP + 100; }
bool near(int x, int y, int cx, int cy, int r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r; }

void playDone(int stars);   // from the star game

void handleInput() {
  uint32_t now = millis();
  if (mode == SLEEPING) {
    if (in.tap && (near(in.tx, in.ty, MOON_X, MOON_Y, MOON_R + 10) || onCat(in.tx, in.ty))) wake();
    return;
  }
  if (mode == MENU) {
    if (!in.tap) return;
    for (int i = 0; i < 3; i++)
      if (near(in.tx, in.ty, MENU_X[i], MENU_Y, MENU_R + 8)) {
        if (i == 0) feed();
        if (i == 1) setMode(PLAYING);
        if (i == 2) startBath();
        return;
      }
    setMode(NORMAL);          // tapped outside: close
    return;
  }
  if (mode == BATH) {
    // scrub: rubbing Fluffy makes bubbles and cleans
    if (in.down && onCat(in.x, in.y) && in.moved) {
      clean = clamp100(clean + 1.4f);
      if (random(100) < 60) spawn(in.x + rnd(-8, 8), in.y + rnd(-8, 8), rnd(-0.5f, 0.5f), rnd(-1.0f, -0.3f), 60, 1);
    }
    if (clean >= 100 && now - modeAt > 1500) {
      for (int i = 0; i < 12; i++) spawn(CAT_CX + rnd(-50, 50), CAT_TOP + rnd(0, 80), rnd(-1, 1), rnd(-1.5f, -0.2f), 40, 3);
      setMode(NORMAL); happyUntil = now + 3000; fun = clamp100(fun + 10); save();
    }
    if (now - modeAt > 45000) setMode(NORMAL);     // gave up scrubbing
    return;
  }
  if (mode == EATING || mode == PLAYING) return;

  // NORMAL
  if (in.tap) {
    if (near(in.tx, in.ty, PAW_X, PAW_Y, PAW_R + 10)) { setMode(MENU); return; }
    if (near(in.tx, in.ty, MOON_X, MOON_Y, MOON_R + 10)) { sleepNow(); return; }
    if (onCat(in.tx, in.ty)) { pat(in.tx, in.ty, true); return; }
  }
  if (in.down && onCat(in.x, in.y) && in.moved) pat(in.x, in.y, false);
}

// ---- drawing -----------------------------------------------------------

// pixel city skyline, made once
struct Bld { int16_t x, w, h; uint32_t seed; uint16_t c; };
Bld blds[14]; int nB = 0;
void makeCity() {
  randomSeed(42);
  int x = 0;
  while (x < 240 && nB < 14) {
    int w = random(16, 30), h = random(30, 80);
    blds[nB++] = {(int16_t)x, (int16_t)w, (int16_t)h, (uint32_t)random(1 << 30), (uint16_t)(random(2) ? PURPLE : MAGENTA)};
    x += w + random(0, 4);
  }
  randomSeed(esp_random());
}

void drawCity(uint32_t t, bool night) {
  const int ground = 178;
  // stars
  for (int i = 0; i < 26; i++) {
    int sx = (i * 97 + 13) % 220 + 10, sy = (i * 53 + 7) % 70 + 20;
    bool tw = ((t / 400 + i * 7) % 11) == 0;
    gfx->fillRect(sx, sy, tw ? 2 : 1, tw ? 2 : 1, tw ? WHITE_ : dim(CYAN, 120));
  }
  // moon
  gfx->fillCircle(178, 44, 11, dim(YELLOW, 200));
  gfx->fillCircle(183, 40, 10, BG);
  // buildings
  for (int i = 0; i < nB; i++) {
    Bld &b = blds[i];
    int top = ground - b.h;
    gfx->fillRect(b.x, top, b.w, b.h, RGB(12, 8, 32));
    gfx->drawFastHLine(b.x, top, b.w, dim(b.c, 200));
    gfx->drawFastVLine(b.x, top, b.h, dim(b.c, 90));
    uint32_t s = b.seed;
    for (int wy = top + 5; wy < ground - 4; wy += 7)
      for (int wx = b.x + 3; wx < b.x + b.w - 3; wx += 5) {
        s = s * 1103515245 + 12345;
        if ((s >> 16) % 3 == 0) gfx->fillRect(wx, wy, 2, 3, (s >> 20) % 2 ? dim(CYAN, 170) : dim(MAGENTA, 170));
      }
    if (i % 4 == 1) {      // antenna with a blinking light
      gfx->drawFastVLine(b.x + b.w / 2, top - 10, 10, dim(b.c, 160));
      if ((t / 600 + i) % 2) gfx->fillRect(b.x + b.w / 2 - 1, top - 12, 3, 3, RED);
    }
  }
  // street
  gfx->fillRect(0, ground, 240, 62, RGB(6, 4, 18));
  glowLine(0, ground, 240, ground, dim(CYAN, 200));
}

Face currentFace(uint32_t t) {
  bool blink = t > nextBlink && t < nextBlink + 140;
  if (t > nextBlink + 140) nextBlink = t + 2200 + random(3000);
  if (mode == SLEEPING) return {EYE_CLOSED, MOUTH_CHEW, false};
  if (mode == EATING) return {EYE_HAPPY, ((t - modeAt) / 180) % 2 ? MOUTH_BIG : MOUTH_CHEW, true};
  if (mode == BATH) return {clean > 70 ? EYE_HAPPY : EYE_CLOSED, MOUTH_SMILE, true};
  if (t < lovedUntil) return {EYE_LOVE, MOUTH_BIG, true};
  if (t < happyUntil) return {EYE_HAPPY, MOUTH_BIG, true};
  if (food < 15 || fun < 15) return {blink ? EYE_BLINK : EYE_SAD, MOUTH_FROWN, false};
  if (energy < 25) return {EYE_SLEEPY, (t / 1500) % 3 == 0 ? MOUTH_O : MOUTH_CHEW, false};
  if (food < 35) return {blink ? EYE_BLINK : EYE_OPEN, MOUTH_O, false};
  return {blink ? EYE_BLINK : EYE_OPEN, MOUTH_SMILE, fun > 60};
}

void drawNeedBubble(uint32_t t) {
  Need n = need();
  if (n == NONE) return;
  int bx = 186, by = 78 + sinf(t / 300.0f) * 3;
  gfx->fillCircle(160, 104, 3, dim(WHITE_, 180));
  gfx->fillCircle(170, 96, 5, dim(WHITE_, 180));
  gfx->fillCircle(bx, by, 22, RGB(20, 16, 48));
  glowRing(bx, by, 22, WHITE_);
  if (n == N_FOOD) drawIcon(ICON(ICON_FISH), bx, by, 3);
  if (n == N_PLAY) drawIcon(ICON(ICON_BALL), bx, by, 4);
  if (n == N_BATH) drawIcon(ICON(ICON_DUCK), bx, by, 4);
  if (n == N_SLEEP) drawIcon(ICON(ICON_MOON), bx, by, 4);
}

void drawParts() {
  for (int i = 0; i < nParts; i++) {
    P &p = parts[i];
    p.x += p.vx; p.y += p.vy;
    int a = min(255, p.life * 8);
    switch (p.kind) {
      case 0: drawIcon(ICON(ICON_HEART), p.x, p.y, 2, dim(MAGENTA, a)); break;
      case 1: gfx->drawCircle(p.x, p.y, 4 + (60 - p.life) / 12, dim(CYAN, a));
              gfx->fillRect(p.x - 2, p.y - 2, 2, 2, dim(WHITE_, a)); break;
      case 2: gfx->setTextSize(2); gfx->setTextColor(dim(PURPLE, a)); gfx->setCursor(p.x, p.y); gfx->print("z"); break;
      case 3: gfx->drawFastHLine(p.x - 3, p.y, 7, dim(YELLOW, a)); gfx->drawFastVLine(p.x, p.y - 3, 7, dim(YELLOW, a)); break;
      case 4: p.vy += 0.15f; gfx->fillRect(p.x, p.y, 3, 3, dim(CYAN, a)); break;
    }
    if (--p.life <= 0) parts[i--] = parts[--nParts];
  }
}

void drawHearts() {
  int h = hearts();
  for (int i = 0; i < 4; i++)
    drawIcon(ICON(ICON_HEART), 96 + i * 16, 26, 2, i < h ? MAGENTA : dim(PURPLE, 90));
}

void drawButtons(uint32_t t) {
  // paw: the menu
  int pr = PAW_R + (need() != NONE ? (int)(sinf(t / 200.0f) * 2) : 0);
  gfx->fillCircle(PAW_X, PAW_Y, pr, RGB(30, 10, 40));
  glowRing(PAW_X, PAW_Y, pr, MAGENTA);
  drawIcon(ICON(ICON_PAW), PAW_X, PAW_Y + 1, 3);
  // moon: sleep
  gfx->fillCircle(MOON_X, MOON_Y, MOON_R, RGB(24, 20, 10));
  glowRing(MOON_X, MOON_Y, MOON_R, mode == SLEEPING ? WHITE_ : YELLOW);
  drawIcon(ICON(ICON_MOON), MOON_X, MOON_Y, 3);
}

void darken() {
  uint16_t *fb = gfx->getFramebuffer();
  for (int i = 0; i < 240 * 240; i++) fb[i] = (fb[i] >> 2) & 0x39E7;
}

void drawMenu(uint32_t t) {
  darken();
  const uint16_t col[3] = {CYAN, MAGENTA, YELLOW};
  for (int i = 0; i < 3; i++) {
    int y = MENU_Y + sinf(t / 300.0f + i) * 3;
    gfx->fillCircle(MENU_X[i], y, MENU_R, RGB(18, 12, 40));
    glowRing(MENU_X[i], y, MENU_R, col[i]);
    if (i == 0) drawIcon(ICON(ICON_FISH), MENU_X[i], y, 4);
    if (i == 1) drawIcon(ICON(ICON_BALL), MENU_X[i], y, 5);
    if (i == 2) drawIcon(ICON(ICON_DUCK), MENU_X[i], y, 5);
  }
}

void drawCat(uint32_t t) {
  int bob = 0;
  if (mode == NORMAL || mode == MENU) bob = (t / 500) % 2 ? 0 : 2;
  if (t < happyUntil) bob = -(int)(fabsf(sinf(t / 130.0f)) * 10);
  int top = CAT_TOP + bob + (mode == SLEEPING ? 10 : 0);
  int cx = CAT_CX + (mode == NORMAL ? (int)(gravX * 4) : 0);
  drawFluffy(cx, top, CAT_S, currentFace(t), clean, mode == SLEEPING ? dim(PURPLE, 200) : 0);
}

void drawFood(uint32_t t) {
  uint32_t k = t - modeAt;
  if (k < 600) drawIcon(ICON(ICON_FISH), CAT_CX, 30 + k * 100 / 600, 4);
  else if (random(100) < 25) spawn(CAT_CX + rnd(-10, 10), CAT_TOP + 66, rnd(-1.5f, 1.5f), rnd(-2, -0.5f), 20, 4);
}

void drawTub() {
  // a bath tub across the bottom of Fluffy
  int y = CAT_TOP + 66;
  gfx->fillRoundRect(42, y, 156, 44, 14, RGB(10, 30, 50));
  gfx->drawRoundRect(42, y, 156, 44, 14, CYAN);
  gfx->drawRoundRect(41, y - 1, 158, 46, 15, dim(CYAN, 100));
  for (int i = 0; i < 9; i++) gfx->drawCircle(54 + i * 16, y + 2, 7 + (i % 3), dim(WHITE_, 200));
}

void draw(uint32_t t) {
  if (nB == 0) makeCity();
  tick();
  handleInput();
  if (mode == PLAYING) return;            // the star game draws itself

  bool night = mode == SLEEPING;
  gfx->fillScreen(night ? RGB(2, 1, 8) : BG);
  drawCity(t, night);
  if (mode == SLEEPING && random(100) < 3) spawn(CAT_CX + 40, CAT_TOP + 10, 0.5f, -0.7f, 70, 2);
  drawCat(t);
  if (mode == BATH) drawTub();
  if (mode == EATING) drawFood(t);
  drawParts();
  drawNeedBubble(t);
  drawHearts();
  drawButtons(t);
  if (battPct() < 15 && !onUsb && (t / 600) % 2) textC("LOW BATTERY", 120, 40, 1, RED);
  if (mode == MENU) drawMenu(t);
  if (mode == SLEEPING) {
    uint16_t *fb = gfx->getFramebuffer();
    for (int i = 0; i < 240 * 240; i++) fb[i] = (fb[i] >> 1) & 0x7BEF;   // lights down
  }
  scanlines();
}

}  // namespace fluffy
