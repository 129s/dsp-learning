#include "raylib.h"
#include "raymath.h"
#include <math.h>

enum {
  SWD = 900, /* D means Default */
  SHD = 600,
  FPS = 60,
};

typedef struct {
  int x, y;
} SPos; /* S means Screen */

typedef struct {
  float freq;
  float amp;
  float phaseD;
  float phaseC; /* C means Current */
  SPos pos;
} Rot;

SPos prjx, prjy, ori;
Rot rot;

void init(void) {
  ori = (SPos){SWD / 4, SHD / 4};
  rot.freq = 0.5;
  rot.amp = 100; /* px */
  rot.phaseD = 90;
}

static inline void update_rot(void) {
  float t = GetTime();
  rot.phaseC = rot.phaseD + rot.freq * 2 * PI * t;
  rot.pos.x = ori.x + rot.amp * cosf(rot.phaseC);
  rot.pos.y = ori.y + rot.amp * sinf(rot.phaseC);
}

static inline void update_prj(void) {
  float t = GetTime();
  int padding = rot.amp * 2;
  prjx.x = rot.pos.x;
  prjx.y = ori.y + padding;
  prjy.x = ori.x + padding;
  prjy.y = rot.pos.y;
}

void update() {
  update_rot();
  update_prj(); /* note update rot before */
}

void draw_point(SPos p) { DrawCircle(p.x, p.y, 2, RAYWHITE); }

void draw_ori(void) { draw_point(ori); }

void draw_rot(void) { draw_point(rot.pos); }

void draw_prj(void) {
  draw_point(prjx);
  draw_point(prjy);
}

void draw(void) {
  ClearBackground(BLACK);
  draw_ori();
  draw_rot();
  draw_prj();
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
