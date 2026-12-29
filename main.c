#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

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
Pos vecz = {0, 0};

SPos pos2screen(Pos p) { return (SPos){p.x + s_ori.x, SHD - p.y - s_ori.y}; }

typedef struct {
  Pos ori;
  float xlen; /* half len of axis, oneside */
  float ylen;
  float xunit;
  float yunit;
} Axis;

typedef float Freq;
typedef Pos Complex;
typedef float (*SpecCalc)(Complex c);
float calc_amp(Pos c) { return hypot(c.x, c.y); }
float calc_phs(Complex c) { return atan2f(c.y, c.x); }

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
  trail_cnt_max = 1024,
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
  Axis a;
} Rot;
Rot rotL, rotR;

float time_s;
float time_speed;
float step_size;
void step(float dt) { time_s += dt; }
bool steped;
bool paused;

void reset(void) {
  time_s = 0;
  time_speed = 0.2;
  step_size = 0.05;
  paused = true;
  steped = false;

  rotL.a = (Axis){.xlen = 128, .ylen = 128, .xunit = 8, .yunit = 8};
  rotL.a.ori = (Pos){-200, -200};
  rotL.freq = 1;
  rotL.amp = 5;
  rotL.phaseD = 0;

  rotR.a = (Axis){.xlen = 128, .ylen = 128, .xunit = 8, .yunit = 8};
  rotR.a.ori = (Pos){200, -200};
  rotR.freq = -1;
  rotR.amp = 10;
  rotR.phaseD = 0;
}

void init(void) { reset(); }

static void update_rot(Rot *rot) {
  rot->phaseC = rot->phaseD + rot->freq * 2 * PI * time_s;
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
      time_s--;
      time_s = ceilf(time_s);
    } else {
      step(-step_size);
    }
  }
  if (IsKeyPressed(KEY_D)) {
    paused = true;
    if (IsKeyDown(KEY_LEFT_CONTROL)) {
      time_s++;
      time_s = floorf(time_s);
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
  update_rot(&rotL);
  update_rot(&rotR);
  update_points();
}

void draw_ori(void) { draw_pos(vecz, BLACK); }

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

void draw_axis(Axis a) {
  Pos o = a.ori;
  Pos xl = Vector2Add(o, (Pos){-a.xlen, 0});
  xl = pos2screen(xl);
  Pos xr = Vector2Add(o, (Pos){a.xlen, 0});
  xr = pos2screen(xr);
  Pos yl = Vector2Add(o, (Pos){0, -a.ylen});
  yl = pos2screen(yl);
  Pos yr = Vector2Add(o, (Pos){0, a.ylen});
  yr = pos2screen(yr);
  DrawLineV(xl, xr, GRAY);
  DrawLineV(yl, yr, GRAY);
}

typedef const char *str;
enum { pad = 16, font_size = 32 };
void draw_info(void) {
  str txt = TextFormat("%.1f", time_s);
  DrawText(txt, pad, pad, font_size, BLACK);
}

float s1(float t) { return 100 * cosf(2 * PI * 3 * (t - time_s) + PI / 4); }
float s2(float t) {
  return 100 * cosf(2 * PI * 3 * (t - time_s) + PI / 4) +
         60 * cosf(2 * PI * 6 * (t - time_s));
}

enum {
  sample_rate = 256,
  unit = 256, /* px */
};
typedef float (*Signal)(float t);
void draw_signal(Signal s) {
  Axis a = {
      .ori = vecz,
      .xunit = 1,
      .yunit = 1,
      .xlen = 256,
      .ylen = 256,
  };
  draw_axis(a);
  Pos p;
  for (int i = 0; i < sample_rate; i++) {
    float t = (float)i / (float)sample_rate;
    p.x = t * unit;
    p.y = s(t);
    draw_pos(p, BLACK);
  }
}
void draw_rot(Rot rot) {
  draw_axis(rot.a);
  Pos p = {.x = rot.amp * cosf(rot.phaseC) * rot.a.xunit,
           .y = rot.amp * sinf(rot.phaseC) * rot.a.yunit};
  draw_vec(rot.a.ori, Vector2Add(p, rot.a.ori), BLACK);
}

Pos probe(Signal s, float f) {
  Pos p = {0, 0};
  for (int i = 0; i < sample_rate; i++) {
    float t = (float)i / (float)sample_rate;
    p.x += cosf(-2 * PI * f * t) * s(t);
    p.y += sinf(-2 * PI * f * t) * s(t);
  }
  p.x /= sample_rate;
  p.y /= sample_rate;
  return p;
}

enum {
  freq_max = 15,
  freq_unit = 12, /* px */
};
void draw_spec(Axis a, Signal s, SpecCalc c) {
  draw_axis(a);
  float fx, fy;
  for (int f = -freq_max; f < freq_max; f++) {
    Pos ft = probe(s, f);
    if (calc_amp(ft) < 0.01f) {
      continue;
    }
    Pos from = {f * a.xunit, 0};
    Pos to = {f * a.xunit, c(ft) * a.yunit};
    from = Vector2Add(from, a.ori);
    to = Vector2Add(to, a.ori);
    draw_vec(from, to, BLACK);
  }
}

void draw_amp_spec(Signal s) {
  Pos o = {-200, 200};
  Axis a = {.ori = o,
            .xlen = freq_max * freq_unit,
            .ylen = 96,
            .xunit = 8,
            .yunit = 1};
  draw_spec(a, s, calc_amp);
}
void draw_phs_spec(Signal s) {
  Pos o = {200, 200};
  Axis a = {.ori = o,
            .xlen = freq_max * freq_unit,
            .ylen = 96,
            .xunit = 8,
            .yunit = 180. / 2 / PI};
  draw_spec(a, s, calc_phs);
}

void draw() {
  ClearBackground(RAYWHITE);
  draw_ori();
  draw_rot(rotL);
  draw_rot(rotR);
  draw_signal(s2);
  draw_amp_spec(s2);
  draw_phs_spec(s2);
  draw_points();
  draw_info();
  if (!paused) {
    step(GetFrameTime() * time_speed);
  }
}
int main(void) {
  InitWindow(SWD, SHD, "learn_dsp");
  SetExitKey(KEY_NULL);
  SetTargetFPS(FPS);
  init();
  for (;;) {
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_M)) {
      break;
    }
    update();
    BeginDrawing();
    draw();
    EndDrawing();
  }
  CloseWindow();
}
