#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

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

void draw_pos(Pos p, Color c) {
  SPos sp = pos2screen(p);
  DrawCircleV(sp, 2, c);
}

void draw_vec(Pos from, Pos to, Color c) {
  SPos f = pos2screen(from);
  SPos t = pos2screen(to);
  DrawLineEx(f, t, 2, c);
  SPos back = Vector2Scale(Vector2Normalize(Vector2Subtract(f, t)), 10.0f);
  DrawLineEx(t, Vector2Add(t, Vector2Rotate(back, 0.45f)), 2, c);
  DrawLineEx(t, Vector2Add(t, Vector2Rotate(back, -0.45f)), 2, c);
}

enum {
  point_cnt_max = 16,
  trail_cnt_max = 256,
};
typedef struct {
  Color color;
  Pos pos; /* in math space */
  Pos trail[trail_cnt_max];
  int trail_idx; /* current pos in wrapped trail[] */
} Point;

typedef struct {
  Point *all_points[point_cnt_max];
  int point_cnt;
} PointPool;
PointPool point_pool = {.point_cnt = 0};

Point *point_new(void) {
  Point *p = malloc(sizeof(Point));
  if (point_pool.point_cnt < point_cnt_max) {
    point_pool.all_points[point_pool.point_cnt] = p;
    point_pool.point_cnt++;
  } else {
    return NULL;
  }
  p->color = BLACK;
  p->trail_idx = 0;
  return p;
}

typedef struct {
  float freq;
  float amp;
  float phaseD;
  float phaseC; /* C means Current */
  Point *point;
  int prjpad;
  Pos prjx, prjy;
} Rot;

Rot rotA, rotB;
Point *sum;

float t;
float step_size;
inline void step(float dt) { t += dt; }
bool steped;
bool paused;

void reset(void) {
  t = 0;
  step_size = 0.2;
  paused = true;
  steped = false;

  rotA.freq = 0.5;
  rotA.amp = 50;
  rotA.phaseD = 0;
  rotB.freq = -0.3;
  rotB.amp = 100;
  rotB.phaseD = 0;
}

void init(void) {
  reset();
  rotA.point = point_new();
  rotB.point = point_new();
  sum = point_new();
}

static void update_rot(Rot *rot) {
  rot->phaseC = rot->phaseD + rot->freq * 2 * PI * t;
  rot->point->pos.x = rot->amp * cosf(rot->phaseC);
  rot->point->pos.y = rot->amp * sinf(rot->phaseC);
  rot->prjx.x = rot->point->pos.x;
  rot->prjx.y = rot->prjpad;
  rot->prjy.x = rot->prjpad;
  rot->prjy.y = rot->point->pos.y;
}

void handle_input(void) {
  if (IsKeyPressed(KEY_R)) {
    reset();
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

void update_points(void) {
  for (int i = 0; i < point_pool.point_cnt; i++) {
    Point *p = point_pool.all_points[i];
    p->trail[p->trail_idx] = p->pos;
    p->trail_idx = (p->trail_idx + 1) % trail_cnt_max;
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
  sum->pos = Vector2Add(rotA.point->pos, rotB.point->pos);
  update_points();
}

void draw_ori(void) { draw_pos(ori, BLACK); }

void draw_points(void) {
  for (int i = 0; i < point_pool.point_cnt; i++) {
    Point *p = point_pool.all_points[i];
    draw_pos(p->pos, p->color);

    for (int age = 0; age < trail_cnt_max; age++) {
      int idx = (p->trail_idx - 1 - age + trail_cnt_max) % trail_cnt_max;
      float fade = (float)age / (float)trail_cnt_max;
      Color c = ColorLerp(p->color, BLANK, fade);
      draw_pos(p->trail[idx], c);
    }
  }
}

void draw_rot(Rot rot, Color c) {
  // draw_pos(rot.prjx);
  // draw_pos(rot.prjy);
  draw_vec(ori, rot.point->pos, c);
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
  draw_vec(ori, sum->pos, GREEN);
  draw_info();
  draw_points();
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
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_M)) {
      CloseWindow();
    }
    update();
    BeginDrawing();
    draw();
    EndDrawing();
  }
}
