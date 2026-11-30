// DATA RUN: tilt to steer, grab the yellow shards, dodge the red hunters.
#pragma once

namespace game {

enum State { READY, PLAY, OVER };
State state = READY;

const float ARENA = 108;
struct V { float x, y; };
V p, pv;                           // player
V shard;
struct Hunter { V pos; float speed; };
Hunter hunters[8]; int nH = 0;
V trail[12]; int trailN = 0;
struct Spark { V pos, vel; int life; uint16_t c; };
Spark sparks[40]; int nS = 0;
int score = 0, best = 0;
uint32_t overAt = 0;

V randInArena(float rmin, float rmax) {
  float a = random(0, 6283) / 1000.0f, r = random(rmin * 10, rmax * 10) / 10.0f;
  return {120 + cosf(a) * r, 120 + sinf(a) * r};
}

void burst(V at, uint16_t c, int n) {
  for (int i = 0; i < n && nS < 40; i++) {
    float a = random(0, 6283) / 1000.0f, s = random(10, 40) / 10.0f;
    sparks[nS++] = {at, {cosf(a) * s, sinf(a) * s}, random(10, 25), c};
  }
}

void begin() { best = prefs.getInt("best", 0); }

void start() {
  p = {120, 120}; pv = {0, 0};
  shard = randInArena(40, 90);
  nH = 0; trailN = 0; nS = 0; score = 0;
  state = PLAY;
}

float dist(V a, V b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }

void update() {
  if (state != PLAY) {
    if (in.tap && (state == READY || millis() - overAt > 800)) start();
    return;
  }
  // steer by tilt
  pv.x = (pv.x + gravX * 0.45f) * 0.94f;
  pv.y = (pv.y + gravY * 0.45f) * 0.94f;
  p.x += pv.x; p.y += pv.y;
  float dx = p.x - 120, dy = p.y - 120, d = sqrtf(dx * dx + dy * dy);
  if (d > ARENA - 6) { p.x = 120 + dx / d * (ARENA - 6); p.y = 120 + dy / d * (ARENA - 6); pv.x *= -0.4f; pv.y *= -0.4f; }

  if (trailN < 12) trail[trailN++] = p;
  else { memmove(trail, trail + 1, 11 * sizeof(V)); trail[11] = p; }

  if (dist(p, shard) < 12) {
    score++;
    burst(shard, YELLOW, 14);
    shard = randInArena(20, 95);
    if (score % 3 == 1 && nH < 8) {
      // spawn a hunter at the far side
      V at = {240 - p.x, 240 - p.y};
      hunters[nH++] = {at, 0.55f + nH * 0.08f};
    }
  }
  for (int i = 0; i < nH; i++) {
    V &h = hunters[i].pos;
    float hx = p.x - h.x, hy = p.y - h.y, hd = sqrtf(hx * hx + hy * hy) + 0.001f;
    float sp = hunters[i].speed + score * 0.01f;
    h.x += hx / hd * sp; h.y += hy / hd * sp;
    // keep hunters from stacking on each other
    for (int j = 0; j < nH; j++) if (j != i) {
      V &o = hunters[j].pos; float ox = h.x - o.x, oy = h.y - o.y, od = sqrtf(ox * ox + oy * oy);
      if (od < 14 && od > 0.01f) { h.x += ox / od * 0.6f; h.y += oy / od * 0.6f; }
    }
    if (hd < 11) {
      state = OVER; overAt = millis();
      burst(p, CYAN, 30); burst(p, RED, 10);
      if (score > best) { best = score; prefs.putInt("best", best); }
    }
  }
}

void drawPlayfield(uint32_t t) {
  // faint hex-ish grid
  for (int r = 30; r <= 90; r += 30) gfx->drawCircle(120, 120, r, dim(PURPLE, 35));
  glowRing(120, 120, ARENA, dim(CYAN, 200));
  // shard: spinning diamond
  float a = t / 300.0f;
  int sx = shard.x, sy = shard.y;
  int x0 = sx + cosf(a) * 7, y0 = sy + sinf(a) * 7, x1 = sx + cosf(a + 1.57f) * 4, y1 = sy + sinf(a + 1.57f) * 4;
  gfx->fillCircle(sx, sy, 9, dim(YELLOW, 40));
  gfx->fillTriangle(x0, y0, x1, y1, 2 * sx - x0, 2 * sy - y0, YELLOW);
  gfx->fillTriangle(x0, y0, 2 * sx - x1, 2 * sy - y1, 2 * sx - x0, 2 * sy - y0, YELLOW);
  // hunters
  for (int i = 0; i < nH; i++) {
    int hx = hunters[i].pos.x, hy = hunters[i].pos.y;
    glowCircle(hx, hy, 5, RED);
    float sa = t / 150.0f + i;
    gfx->drawCircle(hx, hy, 9 + sinf(sa) * 2, dim(RED, 160));
  }
  // trail + player
  if (state == PLAY)
    for (int i = 0; i < trailN; i++) gfx->fillCircle(trail[i].x, trail[i].y, 1 + i / 3, dim(CYAN, 20 + i * 15));
  if (state != OVER) glowCircle(p.x, p.y, 6, CYAN);
  // sparks
  for (int i = 0; i < nS; i++) {
    Spark &s = sparks[i];
    s.pos.x += s.vel.x; s.pos.y += s.vel.y; s.vel.x *= 0.93f; s.vel.y *= 0.93f;
    gfx->fillRect(s.pos.x, s.pos.y, 2, 2, dim(s.c, min(255, s.life * 14)));
    if (--s.life <= 0) { sparks[i--] = sparks[--nS]; }
  }
}

void draw(uint32_t t) {
  update();
  gfx->fillScreen(BG);
  drawPlayfield(t);
  char b[24];
  if (state == PLAY) {
    snprintf(b, sizeof b, "%d", score);
    glowText(b, 120, 20, 2, YELLOW);
  } else if (state == READY) {
    gfx->fillRect(50, 88, 140, 66, dim(BG, 255));
    glowText("DATA RUN", 120, 94, 3, MAGENTA);
    textC("TILT TO STEER", 120, 124, 1, CYAN);
    textC("GRAB SHARDS, DODGE HUNTERS", 120, 134, 1, dim(CYAN, 180));
    if ((t / 500) % 2) textC("TAP TO JACK IN", 120, 148, 1, YELLOW);
    snprintf(b, sizeof b, "BEST %d", best);
    textC(b, 120, 170, 1, dim(YELLOW, 200));
  } else {
    gfx->fillRect(50, 92, 140, 62, dim(BG, 255));
    glowText("FLATLINED", 120, 98, 2, RED);
    snprintf(b, sizeof b, "SCORE %d  BEST %d", score, best);
    textC(b, 120, 122, 1, YELLOW);
    if (millis() - overAt > 800 && (t / 500) % 2) textC("TAP TO RETRY", 120, 140, 1, CYAN);
    if (millis() - overAt < 300) glitchBand(random(80, 160), 10, random(-15, 15));
  }
  scanlines();
}

}  // namespace game
