// SPDX-License-Identifier: GPL-3.0-or-later
#include "view.h"
#include <math.h>
#include <stdlib.h>
static Vec project(View *v, int m, double progress, int a, double scale) {
  double p[3] = {0};
  p[a] = scale;
  if (m >= 0) {
    int b = (m / 6 + 1) % 3, d = (b + 1) % 3;
    double angle = (m / 3 % 2 ? 1 : -1) * (m % 3 == 2 ? -1 : m % 3 + 1) *
                   G_PI_2 * progress;
    double x = p[b];
    p[b] = x * cos(angle) - p[d] * sin(angle);
    p[d] = x * sin(angle) + p[d] * cos(angle);
  }
  double z = p[0] * sin(v->yaw) + p[2] * cos(v->yaw);
  return (Vec){p[0] * cos(v->yaw) - p[2] * sin(v->yaw),
               z * sin(v->pitch) - p[1] * cos(v->pitch),
               z * cos(v->pitch) + p[1] * sin(v->pitch)};
}
static int compare(const void *a, const void *b) {
  double d = ((Tile *)a)->center.z - ((Tile *)b)->center.z;
  return (d > 0) - (d < 0);
}
static void square(cairo_t *cr, double size, double radius) {
  cairo_new_path(cr);
  for (int j = 0; j < 4; j++) {
    double r = size - radius;
    cairo_arc(cr, j == 0 || j == 3 ? r : -r, j < 2 ? r : -r, radius, j * G_PI_2,
              (j + 1) * G_PI_2);
  }
  cairo_close_path(cr);
  cairo_fill(cr);
}
static int corner_color(const void *state, int cell, int a) {
  return color(*(const Cube *)state, cell, a);
}
void render(View *v, cairo_t *cr, int w, int h, Cube c, int m,
            double progress) {
  render_grid(v, cr, w, h, 2, corner_color, &c, m, progress);
}
void render_grid(View *v, cairo_t *cr, int w, int h, int size, Sticker sticker,
                 const void *state, int m, double progress) {
  g_return_if_fail(size >= 2 && size <= 4);
  const char *palette[] = {"#eb4545", "#ff9135", "#f6fafc",
                           "#ffda37", "#10bb88", "#3474ee"};
  double scale = MIN(w, h) / (3.7 * size);
  v->count = 0;
  for (int i = 0; i < size * size * size; i++) {
    int xyz[] = {i % size, i / size % size, i / (size * size)};
    int layer = m >= 0 && xyz[m / 6] == (m / 3 % 2 ? 0 : size - 1) ? m : -1;
    int sides = 0;
    Vec p[3];
    Vec mid = {w * .5, h * .5, 0};
    for (int a = 0; a < 3; a++) {
      p[a] = project(v, layer, progress, a, scale);
      int sign = 2 * xyz[a] - size + 1;
      if (sign > 0)
        sides |= 1 << a;
      mid.x += sign * p[a].x;
      mid.y += sign * p[a].y;
      mid.z += sign * p[a].z;
    }
    for (int a = 0; a < 3; a++) {
      if (xyz[a] != 0 && xyz[a] != size - 1)
        continue;
      int sign = xyz[a] ? 1 : -1;
      if (p[a].z * sign < .001)
        continue;
      Vec pos = {mid.x + sign * p[a].x, mid.y + sign * p[a].y,
                 mid.z + sign * p[a].z};
      v->tiles[v->count++] =
          (Tile){pos,   p[(a + 1) % 3],      p[(a + 2) % 3], 2 * a + (sign < 0),
                 sides, sticker(state, i, a)};
    }
  }
  qsort(v->tiles, v->count, sizeof(Tile), compare);
  for (int i = 0; i < v->count; i++) {
    Tile t = v->tiles[i];
    cairo_save(cr);
    cairo_matrix_t mat = {t.u.x, t.u.y, t.v.x, t.v.y, t.center.x, t.center.y};
    cairo_transform(cr, &mat);
    cairo_set_source_rgb(cr, .065, .08, .11);
    square(cr, 1.01, .08);
    GdkRGBA rgb;
    gdk_rgba_parse(&rgb, palette[t.tint]);
    gdk_cairo_set_source_rgba(cr, &rgb);
    square(cr, .91, .17);
    cairo_set_source_rgba(
        cr, 0, 0, 0,
        .18 * (1 - fabs(t.u.x * t.v.y - t.u.y * t.v.x) / (scale * scale)));
    square(cr, .91, .17);
    cairo_restore(cr);
  }
}
static void local(Tile t, double x, double y, double *u, double *v) {
  double det = t.u.x * t.v.y - t.u.y * t.v.x;
  *u = (x * t.v.y - y * t.v.x) / det;
  *v = (y * t.u.x - x * t.u.y) / det;
}
int hit(View *v, double x, double y) {
  for (int i = v->count - 1; i >= 0; i--) {
    Tile t = v->tiles[i];
    double a, b;
    local(t, x - t.center.x, y - t.center.y, &a, &b);
    if (fabs(a) <= 1 && fabs(b) <= 1)
      return i;
  }
  return -1;
}
int swipe(Tile t, double dx, double dy) {
  double u, v;
  local(t, dx, dy, &u, &v);
  int along = fabs(u) > fabs(v);
  int axis_id = (t.face / 2 + (along ? 2 : 1)) % 3,
      neg = !(t.corner >> axis_id & 1);
  double direction = (along ? u : -v) * (t.face % 2 ? -1 : 1) * (neg ? -1 : 1);
  return axis_id * 6 + 3 * neg + (direction > 0 ? 2 : 0);
}

void render_pair(View *front, View *rear, cairo_t *cr, int w, int h, Cube c,
                 int move, double progress) {
  rear->yaw = front->yaw + G_PI;
  rear->pitch = -front->pitch;
  render(front, cr, w / 2, h, c, move, progress);
  cairo_save(cr);
  cairo_translate(cr, w / 2, 0);
  render(rear, cr, w - w / 2, h, c, move, progress);
  cairo_restore(cr);
  // Keep hit testing in drawing-area coordinates for both cameras.
  for (int i = 0; i < rear->count; i++)
    rear->tiles[i].center.x += w / 2;
}
