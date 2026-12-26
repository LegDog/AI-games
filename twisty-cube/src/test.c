// SPDX-License-Identifier: GPL-3.0-or-later
#include "cube.h"
#include "i18n.h"
int main(void) {
  Cube c = HOME;
  g_assert_false(sequence(&c, "F R X"));
  g_assert_false(score(c));
  for (int m = 0; m < 18; m++) {
    Cube y = turn(c, m);
    g_assert_cmpint(distance_to_goal(y), ==, 1);
    Cube z = turn(y, m / 3 * 3 + 2 - m % 3);
    g_assert_cmpmem(&c, sizeof c, &z, sizeof z);
    for (int j = 1; j < 4; j++)
      y = turn(y, m);
    g_assert_cmpmem(&c, sizeof c, &y, sizeof y);
  }
  g_assert_true(sequence(&c, "R L' U D' F B'"));
  g_assert_false(score(c));
  g_autoptr(GRand) r = g_rand_new_with_seed(42);
  for (int n = 0; n < 1000; n++) {
    g_autofree char *s = scramble(r, 25);
    g_assert_true(sequence(&c, s));
    int d = distance_to_goal(c);
    g_assert_cmpint(d, >, 0);
    g_assert_cmpint(d, <=, 11);
    for (; d; d--) {
      c = turn(c, choose_move(c, 3, r));
      g_assert_cmpint(distance_to_goal(c), ==, d - 1);
    }
    for (int a = 0; a < 3; a++)
      for (int i = 0; i < 8; i++)
        g_assert_cmpint(color(c, i, a), ==, color(c, i & (1 << a), a));
  }
  i18n_set_language(I18N_PORTUGUESE);
  g_assert_cmpstr(_("Hint"), ==, "Dica");
}
