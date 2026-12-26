// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "cube.h"
#include <gtk/gtk.h>
typedef struct {
  double x, y, z;
} Vec;
typedef struct {
  Vec center, u, v;
  int face, corner, tint;
} Tile;
typedef struct {
  double yaw, pitch;
  Tile tiles[6 * 4 * 4];
  int count;
} View;
// Cells are indexed x + size*(y + size*z). Only exterior stickers are read.
typedef int (*Sticker)(const void *state, int cell, int axis);
void render_grid(View *v, cairo_t *cr, int w, int h, int size, Sticker sticker,
                 const void *state, int move, double progress);
void render(View *v, cairo_t *cr, int w, int h, Cube c, int move,
            double progress);
int hit(View *v, double x, double y);
int swipe(Tile t, double dx, double dy);
void render_pair(View *front, View *rear, cairo_t *cr, int w, int h, Cube c,
                 int move, double progress);
