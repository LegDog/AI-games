// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <glib.h>
// Corner index bits indicate positive X,Y,Z. Each slot stores piece and cyclic
// twist.
typedef struct {
  guint8 p[8], t[8];
} Cube;
#define HOME ((Cube){{0, 1, 2, 3, 4, 5, 6, 7}, {0}})
extern const char *moves[18];
int axis(int i, int k);
int color(Cube c, int i, int a);
Cube turn(Cube c, int m);
int score(Cube c);
int parse(const char *s);
gboolean sequence(Cube *c, const char *s);
char *scramble(GRand *r, int n);
int distance_to_goal(Cube c);
int choose_move(Cube c, int mode, GRand *r);
