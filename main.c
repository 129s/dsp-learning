#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>

enum {
  SWD = 900, /* D means Default */
  SHD = 600,
  FPS = 60,
};

typedef Vector2 SPos; /* S means Screen , y axis downwards*/
/* where the ori of the math world on our screen */
SPos s_ori = (SPos){(float)SWD / 2, (float)SHD / 2};

typedef struct {
  float x, y;
} Pos; /* pure math space pos , eq to raylib Vector2 , y axis upwards*/
Pos ori = {0, 0};

SPos pos2screen(Pos p) { return (SPos){p.x + s_ori.x, SHD - p.y - s_ori.y}; }

void draw_pos(Pos p) {
  SPos sp = pos2screen(p);
  DrawCircleV(sp, 2, BLACK);
}

void draw_vec(Pos from, Pos to, Color c) {
  SPos f = pos2screen(from);
  SPos t = pos2screen(to);
  DrawLineEx(f, t, 2, c);
  SPos back = Vector2Scale(Vector2Normalize(Vector2Subtract(f, t)), 10.0f);
  DrawLineEx(t, Vector2Add(t, Vector2Rotate(back, 0.45f)), 2, c);
  DrawLineEx(t, Vector2Add(t, Vector2Rotate(back, -0.45f)), 2, c);
}

typedef struct {
  float freq;
  float amp;
  float phaseD;
  float phaseC; /* C means Current */
  Pos pos;      /* in math space */
  int prjpad;
  Pos prjx, prjy;
} Rot;

Rot rotA, rotB, rotC;

void init(void) {
  rotA.freq = 0.5;
  rotA.amp = 100;
  rotA.phaseD = 0;
  rotA.prjpad = rotA.amp * 2;
  rotB.freq = -0.5;
  rotB.amp = 100;
  rotB.phaseD = 0;
  rotB.prjpad = rotB.amp * 2;
  rotC.freq = rotA.freq + rotB.freq;
  rotC.amp = rotA.amp + rotB.amp;
  rotC.phaseD = rotA.phaseD + rotB.phaseD;
  rotC.prjpad = rotA.prjpad + rotB.prjpad;
}

static void update_rot(Rot *rot) {
  float t = GetTime();
  rot->phaseC = rot->phaseD + rot->freq * 2 * PI * t;
  rot->pos.x = rot->amp * cosf(rot->phaseC);
  rot->pos.y = rot->amp * sinf(rot->phaseC);
  rot->prjx.x = rot->pos.x;
  rot->prjx.y = rot->prjpad;
  rot->prjy.x = rot->prjpad;
  rot->prjy.y = rot->pos.y;
}

static inline void update_prj(void) { float t = GetTime(); }

void update() {
  update_rot(&rotA);
  printf("%.2f\n", rotA.pos.x);
  update_rot(&rotB);
  update_rot(&rotC);
  update_prj(); /* note update rot before */
}

void draw_ori(void) { draw_pos(ori); }

void draw_rot(Rot rot, Color c) {
  draw_pos(rot.pos);
  draw_pos(rot.prjx);
  draw_pos(rot.prjy);
  draw_vec(ori, rot.pos, c);
}

void draw(void) {
  ClearBackground(RAYWHITE);
  draw_ori();
  draw_rot(rotA, RED);
  draw_rot(rotB, BLUE);
  draw_rot(rotC, YELLOW);
}

int main(void) {
  InitWindow(SWD, SHD, "learn_dsp");
  SetTargetFPS(FPS);
  init();
  while (!WindowShouldClose()) {
    update();
    BeginDrawing();
    draw();
    EndDrawing();
  }
}
