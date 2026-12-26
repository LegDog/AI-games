// SPDX-License-Identifier: GPL-3.0-or-later
#include "cube.h"
#include <stdio.h>
int main(int argc, char **argv) {
  int seed = 0, n = 25, limit = 100, runs = 1;
  char *s = NULL, *mode = NULL;
  GOptionEntry opts[] = {
      {"seed", 0, 0, G_OPTION_ARG_INT, &seed, "Seed", NULL},
      {"length", 0, 0, G_OPTION_ARG_INT, &n, "Scramble length", NULL},
      {"scramble", 0, 0, G_OPTION_ARG_STRING, &s, "Moves", NULL},
      {"controller", 0, 0, G_OPTION_ARG_STRING, &mode,
       "random, heuristic, optimal", NULL},
      {"limit", 0, 0, G_OPTION_ARG_INT, &limit, "Move budget", NULL},
      {"runs", 0, 0, G_OPTION_ARG_INT, &runs, "Runs", NULL},
      {0}};
  g_autoptr(GOptionContext) ctx = g_option_context_new(NULL);
  g_option_context_add_main_entries(ctx, opts, NULL);
  if (!g_option_context_parse(ctx, &argc, &argv, NULL) || argc != 1 || n < 1 ||
      runs < 1 || limit < 1)
    return 2;
  if (!mode)
    mode = "optimal";
  int id = !strcmp(mode, "optimal")     ? 3
           : !strcmp(mode, "heuristic") ? 2
           : !strcmp(mode, "random")    ? 1
                                        : 0;
  if (!id)
    return 2;
  puts("seed,controller,scramble,distance,moves,expanded,elapsed_us,solved,"
       "solution");
  for (int j = 0; j < runs; j++) {
    guint start = (guint)seed + j;
    g_autoptr(GRand) r = g_rand_new_with_seed(start);
    g_autofree char *input = s ? g_strdup(s) : scramble(r, n);
    g_strdelimit(input, "\r\t\n", ' ');
    Cube c;
    if (!sequence(&c, input))
      return 2;
    int d = distance_to_goal(c), k = 0;
    GString *path = g_string_new(NULL);
    gint64 t = g_get_monotonic_time();
    while (score(c) && k < limit) {
      int m = choose_move(c, id, r);
      c = turn(c, m);
      if (k++)
        g_string_append_c(path, ' ');
      g_string_append(path, moves[m]);
    }
    g_print("%u,%s,%s,%d,%d,%d,%" G_GINT64_FORMAT ",%d,%s\n", start, mode,
            input, d, k, id == 1 ? 0 : k, g_get_monotonic_time() - t, !score(c),
            path->str);
    g_string_free(path, TRUE);
  }
}
