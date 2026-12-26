// SPDX-License-Identifier: GPL-3.0-or-later
#include "view.h"
static int grid_color(const void *state, int cell, int a) {
  (void)state;
  (void)cell;
  return a;
}
int main(void) {
  cairo_surface_t *s =
      cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 600, 600);
  cairo_t *cr = cairo_create(s);
  View v = {.yaw = .6, .pitch = .4};
  render(&v, cr, 600, 600, HOME, -1, 0);
  g_assert_cmpint(v.count, ==, 12);
  for (int i = 0; i < v.count; i++) {
    Tile t = v.tiles[i];
    g_assert_cmpint(hit(&v, t.center.x, t.center.y), ==, i);
    int m = swipe(t, t.u.x, t.u.y);
    g_assert_cmpint(m / 6, ==, (t.face / 2 + 2) % 3);
    g_assert_cmpint(swipe(t, -t.u.x, -t.u.y), ==, m / 3 * 3 + 2 - m % 3);
  }
  for (int m = 0; m < 18; m++)
    render(&v, cr, 600, 600, HOME, m, .5);
  View rear = {0};
  for (int j = 0; j < 8; j++) {
    v.yaw = .45 + j * G_PI_2;
    v.pitch = j < 4 ? .43 : -.43;
    render_pair(&v, &rear, cr, 600, 600, turn(HOME, 0), -1, 0);
    int faces[6] = {0};
    for (int side = 0; side < 2; side++) {
      View *camera = side ? &rear : &v;
      for (int i = 0; i < camera->count; i++) {
        Tile t = camera->tiles[i];
        faces[t.face]++;
        g_assert_cmpint(hit(camera, t.center.x, t.center.y), ==, i);
      }
    }
    for (int i = 0; i < 6; i++)
      g_assert_cmpint(faces[i], ==, 4);
  }
  for (int size = 3; size <= 4; size++) {
    render_grid(&v, cr, 600, 600, size, grid_color, NULL, -1, 0);
    g_assert_cmpint(v.count, ==, 3 * size * size);
  }
  g_assert_cmpint(cairo_status(cr), ==, CAIRO_STATUS_SUCCESS);
  cairo_destroy(cr);
  cairo_surface_destroy(s);
}
