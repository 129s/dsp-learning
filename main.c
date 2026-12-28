#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

enum {
  SWD = 900, /* D means Default */
  SHD = 600,
  FPS = 60,
};

typedef Vector2 SPos; /* S means Screen , y axis downwards*/
/* where the ori of the math world on our screen */
SPos s_ori = (SPos){(float)SWD / 2, (float)SHD / 2};

/* pure math space pos , eq to raylib Vector2 , y axis upwards*/
typedef Vector2 Pos;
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

Rot rotA, rotB;
Pos sum;

float t;
float step_size;
inline void step(float dt) { t += dt; }
bool steped;
bool paused;
void init(void) {
  t = 0;
  step_size = 0.2;
  paused = true;
  steped = false;
  rotA.freq = 0.5;
  rotA.amp = 50;
  // rotA.phaseD = 0;
  rotA.phaseD = 0;
  rotA.prjpad = rotA.amp * 2;
  rotB.freq = 0.2;
  rotB.amp = 20;
  // rotB.phase = 0;
  rotB.phaseD = 0;
  rotB.prjpad = rotB.amp * 2;
}

static void update_rot(Rot *rot) {
  rot->phaseC = rot->phaseD + rot->freq * 2 * PI * t;
  rot->pos.x = rot->amp * cosf(rot->phaseC);
  rot->pos.y = rot->amp * sinf(rot->phaseC);
  rot->prjx.x = rot->pos.x;
  rot->prjx.y = rot->prjpad;
  rot->prjy.x = rot->prjpad;
  rot->prjy.y = rot->pos.y;
}

void handle_input(void) {
  if (IsKeyPressed(KEY_R)) {
    init();
  }
  if (IsKeyPressed(KEY_SPACE)) {
    paused ^= 1;
  }
  if (IsKeyPressed(KEY_A)) {
    paused = true;
    if (IsKeyDown(KEY_LEFT_CONTROL)) {
      t--;
      t = ceilf(t);
    } else {
      step(-step_size);
    }
  }
  if (IsKeyPressed(KEY_D)) {
    paused = true;
    if (IsKeyDown(KEY_LEFT_CONTROL)) {
      t++;
      t = floorf(t);
    } else {
      step(+step_size);
    }
  }
}

void update() {
  handle_input();
  if (paused && steped) {
    steped = false;
    return;
  }
  steped = true;
  update_rot(&rotA);
  update_rot(&rotB);
  sum = Vector2Add(rotA.pos, rotB.pos);
}

void draw_ori(void) { draw_pos(ori); }

void draw_rot(Rot rot, Color c) {
  draw_pos(rot.prjx);
  draw_pos(rot.prjy);
  draw_vec(ori, rot.pos, c);
}

typedef const char *str;
enum { pad = 16, font_size = 32 };
void draw_info(void) {
  str txt = TextFormat("%.2f", t);
  DrawText(txt, pad, pad, font_size, BLACK);
}

void draw(void) {
  ClearBackground(RAYWHITE);
  draw_ori();
  draw_rot(rotA, RED);
  draw_rot(rotB, BLUE);
  draw_vec(ori, sum, GREEN);
  draw_info();
  if (!paused) {
    step(GetFrameTime());
  }
}

int main(void) {
  InitWindow(SWD, SHD, "learn_dsp");
  SetExitKey(KEY_NULL);
  SetTargetFPS(FPS);
  init();
  for (;;) {
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_R)) {
      CloseWindow();
    }
    update();
    BeginDrawing();
    draw();
    EndDrawing();
  }
}
