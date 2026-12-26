// SPDX-License-Identifier: GPL-3.0-or-later
#include "cube.h"
const char *moves[18] = {"R", "R2", "R'", "L", "L2", "L'", "U", "U2", "U'",
                         "D", "D2", "D'", "F", "F2", "F'", "B", "B2", "B'"};
int axis(int i, int k) { return (0x96 >> i) & 1 ? (3 - k) % 3 : k; }
int color(Cube c, int i, int a) {
  int p = c.p[i], b = axis(p, (axis(i, a) + c.t[i]) % 3);
  return 2 * b + !(p >> b & 1);
}
Cube turn(Cube c, int m) {
  int a = m / 6, b = (a + 1) % 3, d = (a + 2) % 3, negative = m / 3 % 2;
  for (int n = negative ? 3 - m % 3 : 1 + m % 3; n; n--) {
    Cube old = c;
    for (int i = 0; i < 8; i++)
      if ((i >> a & 1) != negative) {
        // Clockwise around positive axis maps (b,d) to (d,-b).
        int j = (i & (1 << a)) | ((i >> d & 1) << b) | ((!(i >> b & 1)) << d);
        c.p[j] = old.p[i];
        c.t[j] = (old.t[i] + axis(i, a) + 3 - axis(j, a)) % 3;
      }
  }
  return c;
}
// Relabel colors by the unique rigid rotation that makes slot zero solved.
static Cube normalize(Cube c) {
  Cube out = HOME;
  int map[6];
  for (int a = 0; a < 3; a++) {
    int f = color(c, 0, a);
    map[f] = 2 * a + 1;
    map[f ^ 1] = 2 * a;
  }
  for (int i = 1; i < 8; i++) {
    int p = 0;
    for (int a = 0; a < 3; a++) {
      int f = map[color(c, i, a)];
      if (!(f & 1))
        p |= 1 << (f / 2);
    }
    out.p[i] = p;
    out.t[i] = axis(p, map[color(c, i, 0)] / 2);
  }
  return out;
}
int score(Cube c) {
  c = normalize(c);
  int s = 0;
  for (int i = 1; i < 8; i++)
    s += (c.p[i] != i) + (c.t[i] != 0);
  return s;
}
int parse(const char *s) {
  for (int i = 0; i < 18; i++)
    if (!strcmp(s, moves[i]))
      return i;
  return -1;
}
gboolean sequence(Cube *c, const char *s) {
  g_auto(GStrv) v = g_strsplit_set(s, " \t\r\n", -1);
  Cube tmp = HOME;
  for (int i = 0; v[i]; i++)
    if (*v[i]) {
      int m = parse(v[i]);
      if (m < 0)
        return FALSE;
      tmp = turn(tmp, m);
    }
  *c = tmp;
  return TRUE;
}
char *scramble(GRand *r, int n) {
  GString *s = g_string_new(NULL);
  Cube c;
  do {
    g_string_truncate(s, 0);
    c = HOME;
    int last = -1;
    for (int i = 0; i < n; i++) {
      int m;
      do
        m = g_rand_int_range(r, 0, 18);
      while (m / 3 == last);
      if (i)
        g_string_append_c(s, ' ');
      g_string_append(s, moves[m]);
      last = m / 3;
      c = turn(c, m);
    }
  } while (n > 0 && !score(c));
  return g_string_free(s, FALSE);
}
#include "search.inc"
