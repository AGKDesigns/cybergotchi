// BYTE: a little neon blob with a visor face.
//  * tap or stroke it to pat it
//  * buttons along the bottom: FEED, PLAY, SLEEP
//  * three arcs round the top: food (cyan), joy (magenta), energy (yellow)
// Stats fall while it runs and are kept in flash. While the board is off,
// BYTE is in cryo and nothing changes.
#pragma once

namespace pet {

float food = 80, joy = 80, energy = 80;
uint32_t ageMin = 0;                  // minutes it has been running
enum Act { IDLE, EAT, PAT, PLAY, SLEEP };
Act act = IDLE;
uint32_t actStart = 0, lastTick = 0, lastSave = 0, nextBlink = 0;
float lookX = 0, lookY = 0;           // eyes follow the tilt

struct Fx { float x, y, vx, vy; int life; uint8_t kind; uint16_t c; };  // kind 0 heart 1 crumb 2 z 3 star
Fx fx[24]; int nFx = 0;

const int CX = 120, CY = 112;         // where it sits
const int BTN_Y = 196;
const int BTN_X[3] = {72, 120, 168};

void addFx(float x, float y, float vx, float vy, int life, uint8_t kind, uint16_t c) {
  if (nFx < 24) fx[nFx++] = {x, y, vx, vy, life, kind, c};
}

void save() {
  prefs.putFloat("pf", food); prefs.putFloat("pj", joy); prefs.putFloat("pe", energy);
  prefs.putULong("pa", ageMin);
  lastSave = millis();
}

void begin() {
  food = prefs.getFloat("pf", 80); joy = prefs.getFloat("pj", 80); energy = prefs.getFloat("pe", 80);
  ageMin = prefs.getULong("pa", 0);
}

float clamp100(float v) { return v < 0 ? 0 : v > 100 ? 100 : v; }

const char *moodText() {
  if (act == SLEEP) return "ZZZ...";
  if (act == EAT) return "NOM NOM";
  if (act == PAT) return "<3";
  if (act == PLAY) return "WHEEE";
  if (food < 20) return "HUNGRY";
  if (energy < 20) return "SLEEPY";
  if (joy < 20) return "BORED";
  if (food + joy + energy > 240) return "THRIVING";
  return "ONLINE";
}

// ---------------------------------------------------------------- logic

void tick() {
  uint32_t now = millis();
  float dtMin = (now - lastTick) / 60000.0f;
  lastTick = now;
  static float minuteAcc = 0;
  minuteAcc += dtMin;
  if (minuteAcc >= 1) { ageMin++; minuteAcc -= 1; }

  if (act == SLEEP) {
    energy += 6 * dtMin;
    food -= 0.5f * dtMin;
    if (energy >= 100) { act = IDLE; energy = 100; }
  } else {
    food -= 1.2f * dtMin;
    energy -= 0.7f * dtMin;
    joy -= (food < 20 ? 2.0f : 0.9f) * dtMin;
  }
  food = clamp100(food); joy = clamp100(joy); energy = clamp100(energy);

  if ((act == EAT || act == PAT || act == PLAY) && now - actStart > 1800) act = IDLE;
  if (now - lastSave > 30000) save();
}

void doAct(Act a) {
  act = a; actStart = millis();
  if (a == EAT) {
    food = clamp100(food + 25); joy = clamp100(joy + 3);
  } else if (a == PLAY) {
    if (energy < 10) { act = IDLE; return; }        // too tired
    joy = clamp100(joy + 15); energy = clamp100(energy - 8); food = clamp100(food - 3);
    for (int i = 0; i < 6; i++) addFx(CX + random(-30, 30), CY - 20, random(-20, 20) / 10.0f, -random(10, 30) / 10.0f, 30, 3, YELLOW);
  } else if (a == PAT) {
    joy = clamp100(joy + 4);
  }
  save();
}

void input() {
  if (in.tap) {
    // buttons
    for (int i = 0; i < 3; i++)
      if (abs(in.tx - BTN_X[i]) < 22 && abs(in.ty - BTN_Y) < 22) {
        if (act == SLEEP && i != 2) return;
        if (i == 0) doAct(EAT);
        if (i == 1) doAct(PLAY);
        if (i == 2) { if (act == SLEEP) act = IDLE; else { act = SLEEP; actStart = millis(); save(); } }
        return;
      }
    // tap anywhere else wakes it; tap on it pats it
    if (act == SLEEP) { act = IDLE; return; }
    if (abs(in.tx - CX) < 45 && abs(in.ty - CY) < 45) {
      doAct(PAT);
      addFx(in.tx, in.ty, random(-10, 10) / 10.0f, -1.5f, 40, 0, MAGENTA);
    }
  }
  // stroking it
  if (in.down && in.moved && act != SLEEP && abs(in.x - CX) < 45 && abs(in.y - CY) < 45) {
    if (act != PAT) doAct(PAT); else actStart = millis();
    joy = clamp100(joy + 0.3f);
    if (random(100) < 25) addFx(in.x, in.y, random(-10, 10) / 10.0f, -1.5f, 40, 0, MAGENTA);
  }
}

// ---------------------------------------------------------------- drawing

void drawHeart(int x, int y, uint16_t c) {
  gfx->fillCircle(x - 3, y, 3, c); gfx->fillCircle(x + 3, y, 3, c);
  gfx->fillTriangle(x - 6, y + 1, x + 6, y + 1, x, y + 8, c);
}

void drawStats() {
  // three arcs across the top, each 50 degrees, filled by its stat
  const float a0[3] = {200, 245, 290};
  const float *v[3] = {&food, &joy, &energy};
  const uint16_t c[3] = {CYAN, MAGENTA, YELLOW};
  for (int i = 0; i < 3; i++) {
    bool low = *v[i] < 20 && (millis() / 300) % 2;
    gfx->fillArc(120, 120, 116, 109, a0[i], a0[i] + 45, dim(c[i], 40));
    if (!low) glowArc(120, 120, 116, 7, a0[i], a0[i] + 45 * *v[i] / 100.0f, c[i]);
  }
}

void drawButton(int i, uint32_t t) {
  int x = BTN_X[i], y = BTN_Y + (i == 1 ? 6 : 0);
  uint16_t c = i == 0 ? CYAN : i == 1 ? MAGENTA : YELLOW;
  bool active = (i == 0 && act == EAT) || (i == 1 && act == PLAY) || (i == 2 && act == SLEEP);
  gfx->fillCircle(x, y, 17, active ? dim(c, 90) : dim(c, 25));
  glowRing(x, y, 17, active ? WHITE_ : c);
  if (i == 0) {           // food capsule
    gfx->fillRoundRect(x - 8, y - 4, 16, 8, 4, c);
    gfx->fillRoundRect(x, y - 4, 8, 8, 4, WHITE_);
  } else if (i == 1) {    // ball
    gfx->fillCircle(x, y, 7, c);
    gfx->drawFastHLine(x - 7, y, 14, BG);
    gfx->drawCircle(x, y, 3, BG);
  } else {                // moon
    gfx->fillCircle(x, y, 8, c);
    gfx->fillCircle(x + 4, y - 3, 7, active ? dim(c, 90) : dim(c, 25));
  }
}

void drawBody(uint32_t t) {
  // idle bob, a hop when playing, a squash when patted
  float bob = sinf(t / 400.0f) * 3;
  float sq = 0;
  if (act == PLAY) { float k = ((t - actStart) % 600) / 600.0f; bob = -fabsf(sinf(k * 3.1416f)) * 28; }
  if (act == PAT) sq = sinf(t / 60.0f) * 3;
  if (act == SLEEP) bob = sinf(t / 900.0f) * 1.5f;
  int x = CX + gravX * 6, y = CY + bob;
  int rw = 40 + sq, rh = 36 - sq;

  uint16_t bodyC = act == SLEEP ? dim(PURPLE, 140) : MAGENTA;
  if (food + joy + energy < 40 && (t / 120) % 7 == 0) x += random(-4, 4);   // glitching when neglected

  // shadow
  gfx->fillEllipse(CX, CY + 42, 30 - bob / 3, 5, dim(PURPLE, 60));
  // antenna
  gfx->drawLine(x, y - rh, x + 6, y - rh - 14, dim(bodyC, 200));
  uint16_t tip = food < 20 ? RED : joy > 60 ? GREEN : YELLOW;
  glowCircle(x + 6, y - rh - 16, 3 + ((t / 400) % 2), act == SLEEP ? dim(tip, 80) : tip);
  // body with glow
  gfx->fillEllipse(x, y, rw + 5, rh + 5, dim(bodyC, 30));
  gfx->fillEllipse(x, y, rw + 2, rh + 2, dim(bodyC, 90));
  gfx->fillEllipse(x, y, rw, rh, bodyC);
  gfx->fillEllipse(x, y + 4, rw - 4, rh - 6, dim(bodyC, 150));
  // feet
  gfx->fillRoundRect(x - 22, y + rh - 4, 14, 8, 4, bodyC);
  gfx->fillRoundRect(x + 8, y + rh - 4, 14, 8, 4, bodyC);
  // visor
  int vx = x - 28, vy = y - 16, vw = 56, vh = 26;
  gfx->fillRoundRect(vx, vy, vw, vh, 9, RGB(8, 4, 20));
  gfx->drawRoundRect(vx, vy, vw, vh, 9, dim(CYAN, 120));

  // eyes
  uint16_t ec = act == SLEEP ? dim(CYAN, 120) : CYAN;
  int ex = lookX * 4, ey = lookY * 3;
  int lx = x - 12 + ex, rx = x + 12 + ex, eyY = vy + 12 + ey;
  bool blink = t > nextBlink && t < nextBlink + 120;
  if (t > nextBlink + 120) nextBlink = t + 2500 + random(3000);
  if (act == SLEEP || blink) {
    gfx->fillRect(lx - 6, eyY, 12, 2, ec); gfx->fillRect(rx - 6, eyY, 12, 2, ec);
  } else if (act == PAT || act == PLAY || (joy > 75 && food > 40)) {
    // happy ^ ^
    for (int s : {lx, rx}) { gfx->drawLine(s - 6, eyY + 3, s, eyY - 3, ec); gfx->drawLine(s, eyY - 3, s + 6, eyY + 3, ec);
                             gfx->drawLine(s - 6, eyY + 4, s, eyY - 2, ec); gfx->drawLine(s, eyY - 2, s + 6, eyY + 4, ec); }
  } else if (food < 20 || joy < 20) {
    // sad: small eyes, sloped brows
    gfx->fillRoundRect(lx - 3, eyY - 2, 6, 6, 2, ec); gfx->fillRoundRect(rx - 3, eyY - 2, 6, 6, 2, ec);
    gfx->drawLine(lx - 6, eyY - 5, lx + 4, eyY - 8, ec); gfx->drawLine(rx - 4, eyY - 8, rx + 6, eyY - 5, ec);
  } else {
    gfx->fillRoundRect(lx - 4, eyY - 6, 8, 12, 3, ec); gfx->fillRoundRect(rx - 4, eyY - 6, 8, 12, 3, ec);
    gfx->fillRect(lx - 1, eyY - 4, 2, 3, WHITE_); gfx->fillRect(rx - 1, eyY - 4, 2, 3, WHITE_);
  }
  // mouth
  int my = y + 16;
  if (act == EAT) {
    int open = ((t - actStart) / 150) % 2 ? 6 : 2;
    gfx->fillEllipse(x, my, 6, open, RGB(20, 0, 20));
    gfx->drawEllipse(x, my, 6, open, YELLOW);
  } else if (act == SLEEP) {
    gfx->drawFastHLine(x - 3, my, 6, dim(YELLOW, 120));
  } else if (food < 20 || joy < 20) {
    gfx->drawLine(x - 5, my + 2, x, my - 1, YELLOW); gfx->drawLine(x, my - 1, x + 5, my + 2, YELLOW);
  } else {
    gfx->drawLine(x - 5, my - 1, x, my + 2, YELLOW); gfx->drawLine(x, my + 2, x + 5, my - 1, YELLOW);
  }
  // cheeks when happy
  if (joy > 60 && act != SLEEP) { gfx->fillCircle(x - 26, y + 8, 3, dim(RED, 160)); gfx->fillCircle(x + 26, y + 8, 3, dim(RED, 160)); }
}

void drawFood(uint32_t t) {
  if (act != EAT) return;
  uint32_t k = t - actStart;
  if (k < 500) {          // capsule drops in
    int y = 40 + k * (CY - 30) / 500;
    gfx->fillRoundRect(CX - 7, y, 14, 7, 3, CYAN);
    gfx->fillRoundRect(CX, y, 7, 7, 3, WHITE_);
  } else if (random(100) < 30) {
    addFx(CX + random(-6, 6), CY + 16, random(-20, 20) / 10.0f, -random(5, 20) / 10.0f, 18, 1, CYAN);
  }
}

void drawFx() {
  for (int i = 0; i < nFx; i++) {
    Fx &f = fx[i];
    f.x += f.vx; f.y += f.vy;
    if (f.kind == 1) f.vy += 0.15f; else f.vx *= 0.97f;
    uint16_t c = dim(f.c, min(255, f.life * 10));
    if (f.kind == 0) drawHeart(f.x, f.y, c);
    else if (f.kind == 1) gfx->fillRect(f.x, f.y, 2, 2, c);
    else if (f.kind == 2) { gfx->setTextSize(1 + (f.life < 40)); gfx->setTextColor(c); gfx->setCursor(f.x, f.y); gfx->print("z"); }
    else { gfx->drawFastHLine(f.x - 3, f.y, 7, c); gfx->drawFastVLine(f.x, f.y - 3, 7, c); }
    if (--f.life <= 0) fx[i--] = fx[--nFx];
  }
}

void draw(uint32_t t) {
  if (lastTick == 0) lastTick = millis();
  tick();
  input();
  lookX += (constrain(gravX, -1.0f, 1.0f) - lookX) * 0.1f;
  lookY += (constrain(gravY - 0.5f, -1.0f, 1.0f) - lookY) * 0.1f;
  if (act == SLEEP && random(100) < 3) addFx(CX + 20, CY - 30, 0.4f, -0.6f, 60, 2, PURPLE);

  gfx->fillScreen(act == SLEEP ? RGB(2, 1, 6) : BG);
  // floor grid
  for (int i = 0; i < 5; i++) gfx->drawFastHLine(30, 158 + i * i * 2, 180, dim(PURPLE, 40 + i * 15));
  drawStats();
  drawFood(t);
  drawBody(t);
  drawFx();
  for (int i = 0; i < 3; i++) drawButton(i, t);

  glowText(moodText(), 120, 24, 1, act == SLEEP ? PURPLE : GREEN);
  char b[24];
  if (ageMin < 120) snprintf(b, sizeof b, "BYTE  AGE %lum", ageMin);
  else snprintf(b, sizeof b, "BYTE  AGE %luh", ageMin / 60);
  textC(b, 120, 166, 1, dim(CYAN, 160));
  scanlines();
}

}  // namespace pet
