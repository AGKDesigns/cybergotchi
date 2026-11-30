// Pixel art: placeholder Fluffy and icons, drawn from text grids.
// One character per pixel:
//   .  clear       o  outline (cyan)    b  body (navy)     p  pink
//   c  eye cyan    w  white             y  yellow          r  orange
//   m  mud         k  dark
// These stand in until the generated sprites arrive.
#pragma once

uint16_t pixColor(char ch) {
  switch (ch) {
    case 'o': return CYAN;
    case 'b': return RGB(22, 16, 52);
    case 'p': return RGB(255, 110, 210);
    case 'c': return CYAN;
    case 'w': return WHITE_;
    case 'y': return YELLOW;
    case 'r': return RGB(255, 140, 40);
    case 'm': return RGB(130, 85, 45);
    case 'k': return RGB(10, 6, 24);
    case 'g': return GREEN;
    default:  return 0;
  }
}

// Draw a grid of rows at (x, y), each pixel s x s. Outline pixels get a glow.
void drawGrid(const char *const *rows, int n, int x, int y, int s, uint16_t tint = 0, bool flip = false) {
  int w = strlen(rows[0]);
  for (int r = 0; r < n; r++)
    for (int c = 0; c < w; c++) {
      char ch = rows[r][flip ? w - 1 - c : c];
      if (ch == 'o' || ch == 'c' || ch == 'y' || ch == 'p')
        gfx->fillRect(x + c * s - 1, y + r * s - 1, s + 2, s + 2, dim(tint ? tint : pixColor(ch), 60));
    }
  for (int r = 0; r < n; r++)
    for (int c = 0; c < w; c++) {
      char ch = rows[r][flip ? w - 1 - c : c];
      if (ch == '.' || ch == ' ') continue;
      gfx->fillRect(x + c * s, y + r * s, s, s, tint && ch != 'b' && ch != 'k' ? tint : pixColor(ch));
    }
}

// ---------------------------------------------------------------- Fluffy
// 24 x 19. Only the left 12 columns are written; the right is mirrored.

const char *FLUFFY_HALF[] = {
  "...oo.......",
  "...opo......",
  "...oppo.....",
  "...opppo....",
  "..oppppooooo",
  ".obbbbbbbbbb",
  ".obbbbbbbbbb",
  "obbbbbbbbbbb",
  "obbbbbbbbbbb",
  "obbbbbbbbbbb",
  "obbbbbbbbbbb",
  "obbbbbbbbbbb",
  "obbbbbbbbbbb",
  ".obbbbbbbbbb",
  ".obbbbbbbbbb",
  "..obbbbbbbbb",
  "...oobbbbbbb",
  ".....obbobbb",
  ".....ooooooo",
};
const int FL_W = 24, FL_H = 19;
char flBuf[FL_H][FL_W + 1];

// eyes: 3 x 3, left eye at column 6, right eye mirrored at column 15
const char *EYE_OPEN[]   = {".wc", ".cc", ".cc"};
const char *EYE_BLINK[]  = {"...", "...", ".cc"};
const char *EYE_HAPPY[]  = {"...", ".c.", "c.c"};
const char *EYE_LOVE[]   = {"p.p", "ppp", ".p."};
const char *EYE_SLEEPY[] = {"...", "ccc", ".cc"};
const char *EYE_SAD[]    = {".cc", ".cc", "w.."};
const char *EYE_CLOSED[] = {"...", "c.c", ".c."};
// mouths: 4 x 2 at columns 10-13, rows 12-13
const char *MOUTH_SMILE[] = {"c..c", ".cc."};
const char *MOUTH_BIG[]   = {"cccc", ".pp."};
const char *MOUTH_O[]     = {".pp.", ".pp."};
const char *MOUTH_FROWN[] = {".cc.", "c..c"};
const char *MOUTH_CHEW[]  = {"....", ".cc."};

struct Face { const char **eyes; const char **mouth; bool cheeks; };

// mud spots, as (row, col, how clean before it disappears)
const uint8_t MUD[][3] = {{6, 4, 90}, {6, 5, 70}, {7, 4, 50}, {7, 3, 85}, {14, 16, 95}, {14, 17, 60},
                          {15, 17, 40}, {10, 19, 75}, {9, 20, 55}, {5, 14, 80}, {16, 9, 65}, {15, 8, 30}};

void buildFluffy(Face f, float clean) {
  for (int r = 0; r < FL_H; r++) {
    for (int c = 0; c < FL_W; c++) flBuf[r][c] = FLUFFY_HALF[r][c < 12 ? c : 23 - c];
    flBuf[r][FL_W] = 0;
  }
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 3; c++) {
      char e = f.eyes[r][c];
      if (e != '.') { flBuf[9 + r][6 + c] = e; flBuf[9 + r][17 - c] = e; }
    }
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 4; c++)
      if (f.mouth[r][c] != '.') flBuf[12 + r][10 + c] = f.mouth[r][c];
  if (f.cheeks) { flBuf[12][4] = flBuf[12][5] = flBuf[12][18] = flBuf[12][19] = 'p'; }
  for (auto &m : MUD)
    if (clean < m[2] && flBuf[m[0]][m[1]] == 'b') flBuf[m[0]][m[1]] = 'm';
}

void drawFluffy(int cx, int top, int s, Face f, float clean, uint16_t tint = 0) {
  buildFluffy(f, clean);
  const char *rows[FL_H];
  for (int r = 0; r < FL_H; r++) rows[r] = flBuf[r];
  drawGrid(rows, FL_H, cx - FL_W * s / 2, top, s, tint);
}

// ---------------------------------------------------------------- icons

const char *ICON_FISH[] = {
  "..cccc..c.",
  ".cccccccc.",
  "cwccccccc.",
  ".cccccccc.",
  "..cccc..c.",
};
const char *ICON_BALL[] = {
  "..ppp..",
  ".ppppp.",
  "pwppppp",
  "yyyyyyy",
  "ppppppp",
  ".ppppp.",
  "..ppp..",
};
const char *ICON_DUCK[] = {
  "...yyy..",
  "..yykyrr",
  "...yyy..",
  "y.yyyyy.",
  "yyyyyyyy",
  ".yyyyyy.",
  "..yyyy..",
};
const char *ICON_MOON[] = {
  "..yyyy.",
  ".yyy...",
  "yyy....",
  "yyy....",
  "yyy....",
  ".yyy...",
  "..yyyy.",
};
const char *ICON_PAW[] = {
  "..pp.pp..",
  "..pp.pp..",
  "pp.....pp",
  "pp.ppp.pp",
  "..ppppp..",
  ".ppppppp.",
  ".ppppppp.",
  "..ppppp..",
};
const char *ICON_HEART[] = {
  ".pp.pp.",
  "ppppppp",
  "ppppppp",
  ".ppppp.",
  "..ppp..",
  "...p...",
};
const char *ICON_STAR[] = {
  "...y...",
  "...y...",
  "yyyyyyy",
  ".yyyyy.",
  "..yyy..",
  ".yy.yy.",
  "y.....y",
};

#define ICON(name) name, (int)(sizeof(name) / sizeof(name[0]))

// draw an icon centred on (cx, cy)
void drawIcon(const char *const *rows, int n, int cx, int cy, int s, uint16_t tint = 0) {
  int w = strlen(rows[0]);
  drawGrid(rows, n, cx - w * s / 2, cy - n * s / 2, s, tint);
}
