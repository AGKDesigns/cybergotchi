// Fluffy the cat.
//
// For small hands: pat Fluffy by touching or stroking it. One big paw button
// opens three big choices: FOOD, PLAY, BATH. The moon puts Fluffy to bed.
// When Fluffy wants something, the thing appears in a thought bubble.
// Fluffy never dies; ignored, it just gets sad until someone cares.
// Fluffy has two homes: the neon city and a cosy cat cafe. The button at
// the bottom right (a mug, or a house) takes Fluffy to the other one.
// While the board is switched off, Fluffy is frozen.
#pragma once

namespace fluffy {

// ---- tuning ------------------------------------------------------------
const int BED_H = 19, BED_M = 30;          // bedtime
const int WAKE_H = 7, WAKE_M = 0;          // morning
const float FOOD_PER_MIN = 0.45f, FUN_PER_MIN = 0.5f, ENERGY_PER_MIN = 0.3f;
const float NIGHT_SLEEP_PER_MIN = 3.0f;
const uint32_t NAP_MS = 30000;              // a daytime nap always takes 30 s, then energy is full

// ---- state -------------------------------------------------------------
float food = 70, fun = 70, energy = 80, clean = 100;
enum Mode { NORMAL, MENU, EATING, BATH, SLEEPING, PLAYING };
Mode mode = NORMAL;
uint32_t modeAt = 0, lastTick = 0, lastSave = 0, nextBlink = 0, nextMess = 0, lovedUntil = 0, happyUntil = 0;
bool nightWoken = false;
bool wantsAttention = false;          // a need came up: show Fluffy, not the clock
uint32_t nightWokenAt = 0;
uint32_t napAt = 0;                   // when a daytime nap started, 0 = not napping
float napFrom = 0;                    // energy when it started
uint8_t place = 0;                    // 0 the city, 1 the cat cafe
uint32_t travelAt = 0;                // when a trip started, 0 = not travelling
const uint32_t TRAVEL_MS = 900;       // fade out, change place, fade in

// layout
const int CAT_CX = 120;
const int PAW_X = 120, PAW_Y = 206, PAW_R = 24;
const int MOON_X = 58, MOON_Y = 62, MOON_R = 20;
const int MENU_Y = 118, MENU_R = 32;
const int MENU_X[3] = {50, 120, 190};
const int TRAVEL_X = 186, TRAVEL_Y = 180, TRAVEL_R = 18;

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
  place = prefs.getUChar("fp", 0) ? 1 : 0;
}
void setMode(Mode m) { mode = m; modeAt = millis(); }
bool busy() { return mode == MENU || mode == BATH || mode == PLAYING || mode == EATING || travelAt; }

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
    food = clamp100(food - 0.1f * dt);
    if (napAt) {
      // daytime nap: energy fills up evenly over NAP_MS, then Fluffy wakes
      float p = (now - napAt) / (float)NAP_MS;
      energy = clamp100(napFrom + (100 - napFrom) * (p > 1 ? 1 : p));
      if (p >= 1) { napAt = 0; energy = 100; setMode(NORMAL); happyUntil = now + 3000; }
    } else {
      energy = clamp100(energy + NIGHT_SLEEP_PER_MIN * dt);
      // morning: wake up
      if (!isNight() && energy >= 100) { setMode(NORMAL); happyUntil = now + 3000; }
    }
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

  // a new need wakes the screen (once per need, never at night)
  static Need lastNeed = NONE;
  Need n = mode == NORMAL ? need() : NONE;
  if (n != NONE && n != lastNeed && !isNight()) {
    activity();                         // backlight back on
    happyUntil = now + 1200;            // a little hop to say hello
    wantsAttention = true;
  }
  if (n == NONE) wantsAttention = false;
  lastNeed = n;
}

// ---- actions -----------------------------------------------------------
void feed() {
  setMode(EATING);
  food = clamp100(food + 35); fun = clamp100(fun + 5);
  save();
}
void startBath() { setMode(BATH); }
void sleepNow() {
  setMode(SLEEPING);
  if (!isNight()) { napAt = millis(); napFrom = energy; }
  save();
}
void wake() {
  setMode(NORMAL);
  napAt = 0;
  if (isNight()) { nightWoken = true; nightWokenAt = millis(); }
}
void pat(int x, int y, bool burst) {
  lovedUntil = millis() + 900;
  fun = clamp100(fun + (burst ? 3 : 0.4f));
  if (burst || random(100) < 20) spawn(x, y, rnd(-0.8f, 0.8f), rnd(-2.2f, -1.2f), 45, 0);
}
bool onCat(int x, int y) { return abs(x - CAT_CX) < 60 && y > 184 - 112 && y < 186; }
bool near(int x, int y, int cx, int cy, int r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r; }

void playDone(int stars);   // from the star game

void handleInput() {
  uint32_t now = millis();
  static bool swapped = false;
  if (serialTravel && mode == NORMAL && !travelAt) { serialTravel = false; travelAt = now; }
  if (travelAt) {                         // on the way: change place halfway, through the dark
    if (!swapped && now - travelAt > TRAVEL_MS / 2) { swapped = true; place ^= 1; prefs.putUChar("fp", place); }
    if (now - travelAt > TRAVEL_MS) { travelAt = 0; swapped = false; }
    return;
  }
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
      for (int i = 0; i < 12; i++) spawn(CAT_CX + rnd(-50, 50), rnd(80, 170), rnd(-1, 1), rnd(-1.5f, -0.2f), 40, 3);
      setMode(NORMAL); happyUntil = now + 3000; fun = clamp100(fun + 10); save();
    }
    if (now - modeAt > 45000) setMode(NORMAL);     // gave up scrubbing
    return;
  }
  if (mode == EATING || mode == PLAYING) return;

  // NORMAL
  if (in.tap) {
    if (near(in.tx, in.ty, TRAVEL_X, TRAVEL_Y, TRAVEL_R + 8)) { travelAt = now; happyUntil = now + 700; return; }
    if (near(in.tx, in.ty, PAW_X, PAW_Y, PAW_R + 10)) { setMode(MENU); return; }
    if (near(in.tx, in.ty, MOON_X, MOON_Y, MOON_R + 10)) { sleepNow(); return; }
    if (onCat(in.tx, in.ty)) { pat(in.tx, in.ty, true); return; }
  }
  if (in.down && onCat(in.x, in.y) && in.moved) pat(in.x, in.y, false);
}

// ---- drawing -----------------------------------------------------------

const int CAT_BOTTOM = 184;   // where Fluffy's paws rest

void drawCity(uint32_t t, bool night) {
  drawSprite(BG_CITY, 0, 0);
  // a few stars twinkle
  static const uint8_t TW[][2] = {{62, 30}, {150, 22}, {205, 70}, {34, 96}, {112, 52}};
  for (int i = 0; i < 5; i++)
    if (((t / 350) + i * 5) % 9 == 0) {
      gfx->drawFastHLine(TW[i][0] - 2, TW[i][1], 5, WHITE_);
      gfx->drawFastVLine(TW[i][0], TW[i][1] - 2, 5, WHITE_);
    }
}

// in the cafe Fluffy has a cosy look, once that art exists
#ifdef HAVE_CAFE_FLUFFY
#define FL(n) (fluffy::place ? ::FLC_##n : ::FL_##n)
#else
#define FL(n) ::FL_##n
#endif

const Sprite &currentSprite(uint32_t t) {
  bool blink = t > nextBlink && t < nextBlink + 150;
  if (t > nextBlink + 150) nextBlink = t + 2200 + random(3000);
  if (mode == SLEEPING) return (t / 1100) % 2 ? FL(SLEEP1) : FL(SLEEP2);
  if (mode == EATING) return ((t - modeAt) / 260) % 2 ? FL(EAT1) : FL(EAT2);
  if (mode == BATH) return (t / 450) % 2 ? FL(BATH1) : FL(BATH2);
  if (t < lovedUntil) return FL(LOVE);
  if (t < happyUntil) return FL(HAPPY);
  if (food < 15 || fun < 15) return FL(SAD);
  if (energy < 25) return FL(SLEEPY);
  if (food < 35) return FL(HUNGRY);
  if (clean < 45) return blink ? FL(BLINK) : FL(DIRTY);
  if (blink) return FL(BLINK);
  if (fun > 60 && (t / 1000) % 12 == 0) return FL(CALM);    // a contented moment now and then
  return FL(IDLE);
}

// play and bath get a thought bubble; hungry and sleepy frames show it themselves
void drawNeedBubble(uint32_t t) {
  Need n = need();
  if (n != N_PLAY && n != N_BATH) return;
  int bx = 192, by = 74 + sinf(t / 300.0f) * 3;
  drawSpriteC(IC_THOUGHT_L, bx, by);
  drawSpriteC(n == N_PLAY ? IC_BALL_S : IC_DUCK_S, bx + 2, by - 4);
}

void drawParts() {
  for (int i = 0; i < nParts; i++) {
    P &p = parts[i];
    p.x += p.vx; p.y += p.vy;
    int a = min(255, p.life * 8);
    switch (p.kind) {
      case 0: drawSpriteC(IC_HEART_S, p.x, p.y, a); break;
      case 1: drawSpriteScaled(IC_BUBBLE_S, p.x, p.y, 0.6f + (60 - p.life) / 80.0f, a); break;
      case 2: drawSpriteC(IC_ZZZ_S, p.x, p.y, a); break;
      case 3: drawSpriteScaled(IC_STAR_S, p.x, p.y, 0.6f, a); break;
      case 4: p.vy += 0.15f; gfx->fillRect(p.x, p.y, 3, 3, dim(WHITE_, a)); break;
    }
    if (--p.life <= 0) parts[i--] = parts[--nParts];
  }
}

void drawHearts() {
  int h = hearts();
  for (int i = 0; i < 4; i++) drawSpriteC(IC_HEART_S, 87 + i * 22, 22, i < h ? 255 : 55);
}

void drawButtons(uint32_t t) {
  // paw: opens the menu, and pulses when Fluffy wants something
  bool wants = need() != NONE;
  float sc = wants ? 1.0f + 0.08f * sinf(t / 180.0f) : 1.0f;
  if (wants) gfx->fillCircle(PAW_X, PAW_Y, 27, dim(place ? cafe::ORANGE : MAGENTA, 50 + 40 * sinf(t / 180.0f)));
  drawSpriteScaled(IC_PAW_L, PAW_X, PAW_Y, sc);
  // moon: bedtime
  gfx->fillCircle(MOON_X, MOON_Y, MOON_R, place ? RGB(60, 26, 30) : RGB(24, 20, 40));
  glowRing(MOON_X, MOON_Y, MOON_R, mode == SLEEPING ? WHITE_ : dim(YELLOW, 200));
  drawSpriteScaled(IC_MOON_L, MOON_X, MOON_Y, 0.62f);
  // travel: shows where you can go
  if (mode == SLEEPING) return;
  gfx->fillCircle(TRAVEL_X, TRAVEL_Y, TRAVEL_R, place ? RGB(60, 26, 30) : RGB(24, 20, 40));
  glowRing(TRAVEL_X, TRAVEL_Y, TRAVEL_R, place ? dim(cafe::CREAM, 220) : dim(cafe::AMBER, 230));
  if (place) cafe::iconHouse(TRAVEL_X, TRAVEL_Y + 1); else cafe::iconCup(TRAVEL_X - 1, TRAVEL_Y + 2);
}

void darken() {
  uint16_t *fb = gfx->getFramebuffer();
  for (int i = 0; i < 240 * 240; i++) fb[i] = (fb[i] >> 2) & 0x39E7;
}

void drawMenu(uint32_t t) {
  darken();
  const uint16_t neon[3] = {CYAN, MAGENTA, YELLOW}, warm[3] = {cafe::AMBER, cafe::BERRY, cafe::TEAL};
  const uint16_t *col = place ? warm : neon;
  const Sprite *ic[3] = {&IC_BOWL_L, &IC_BALL_L, &IC_DUCK_L};
  for (int i = 0; i < 3; i++) {
    int y = MENU_Y + sinf(t / 300.0f + i) * 3;
    gfx->fillCircle(MENU_X[i], y, MENU_R, place ? RGB(44, 20, 22) : RGB(18, 12, 40));
    glowRing(MENU_X[i], y, MENU_R, col[i]);
    drawSpriteC(*ic[i], MENU_X[i], y);
  }
}

void drawCat(uint32_t t) {
  int bob = 0;
  if (mode == NORMAL || mode == MENU) bob = (t / 500) % 2 ? 0 : 2;
  if (t < happyUntil && mode == NORMAL) bob = -(int)(fabsf(sinf(t / 130.0f)) * 10);
  int cx = CAT_CX + (mode == NORMAL ? (int)(gravX * 4) : 0);
  const Sprite &s = currentSprite(t);
  drawSprite(s, cx - s.w / 2, CAT_BOTTOM - s.h + bob);
}

void draw(uint32_t t) {
  tick();
  handleInput();
  if (mode == PLAYING) return;            // the star game draws itself

  if (place) cafe::draw(t); else drawCity(t, mode == SLEEPING);
  drawCat(t);
  if (mode == EATING && random(100) < 20) spawn(CAT_CX + rnd(-10, 10), CAT_BOTTOM - 40, rnd(-1.5f, 1.5f), rnd(-2, -0.5f), 20, 4);
  if (mode == SLEEPING && random(100) < 2) spawn(CAT_CX + 40, CAT_BOTTOM - 90, 0.4f, -0.6f, 70, 2);
  drawParts();
  drawNeedBubble(t);
  drawHearts();
  drawButtons(t);
  if (battPct() < 15 && !onUsb && (t / 600) % 2) glowText("LOW BATTERY", 120, 40, 2, RED);
  if (mode == MENU) drawMenu(t);
  if (mode == SLEEPING) {
    uint16_t *fb = gfx->getFramebuffer();
    for (int i = 0; i < 240 * 240; i++) fb[i] = (fb[i] >> 1) & 0x7BEF;   // lights down
    if (napAt) {                          // nap countdown, drawn after the dimming so it stays bright
      uint32_t el = t - napAt;
      int left = el >= NAP_MS ? 0 : (NAP_MS - el + 999) / 1000;
      char buf[8]; snprintf(buf, sizeof buf, "%d", left);
      glowText(buf, 120, 44, 3, YELLOW);
    }
  }
  if (travelAt) {                         // fade to dark and back
    uint32_t e = t - travelAt, half = TRAVEL_MS / 2;
    int k = e < half ? e * 5 / half : e < TRAVEL_MS ? (TRAVEL_MS - e) * 5 / half : 0;   // 0..4, 4 = black
    static const uint16_t MASK[4] = {0xFFFF, 0x7BEF, 0x39E7, 0x18E3};
    uint16_t *fb = gfx->getFramebuffer();
    if (k >= 4) memset(fb, 0, 240 * 240 * 2);
    else if (k > 0) for (int i = 0; i < 240 * 240; i++) fb[i] = (fb[i] >> k) & MASK[k];
  }
}

}  // namespace fluffy
