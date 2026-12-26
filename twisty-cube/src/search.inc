// SPDX-License-Identifier: GPL-3.0-or-later
// Independent Lehmer permutation and base-three twist coordinates.
enum { P = 5040, T = 729, N = P * T };
static guint8 dist[N];
static int rank_p(Cube c) {
  int v = 0;
  for (int i = 1; i <= 7; i++) {
    v *= 8 - i;
    for (int j = i + 1; j <= 7; j++)
      v += c.p[j] < c.p[i];
  }
  return v;
}
static int rank_t(Cube c) {
  int v = 0;
  for (int i = 1; i <= 6; i++)
    v = v * 3 + c.t[i];
  return v;
}
static void build(void) {
  static guint16 perm[P][9], twist[T][9];
  for (int x = 0; x < P; x++) {
    Cube c = HOME;
    int v = x;
    for (int i = 7; i >= 1; i--) {
      c.p[i] = 1 + v % (8 - i);
      v /= 8 - i;
      for (int j = i + 1; j <= 7; j++)
        if (c.p[j] >= c.p[i])
          c.p[j]++;
    }
    v = x;
    int sum = 0;
    for (int i = 6; i >= 1; i--) {
      c.t[i] = v % 3;
      sum += v % 3;
      v /= 3;
    }
    c.t[7] = (18 - sum) % 3;
    for (int k = 0; k < 9; k++) {
      Cube y = turn(c, k / 3 * 6 + k % 3);
      perm[x][k] = rank_p(y);
      if (x < T)
        twist[x][k] = rank_t(y);
    }
  }
  g_autofree int *q = g_new(int, N);
  memset(dist, 255, N);
  dist[0] = 0;
  q[0] = 0;
  int end = 1;
  for (int i = 0; i < end; i++) {
    int x = q[i];
    for (int k = 0; k < 9; k++) {
      int y = perm[x / T][k] * T + twist[x % T][k];
      if (dist[y] == 255) {
        dist[y] = dist[x] + 1;
        q[end++] = y;
      }
    }
  }
  g_assert_cmpint(end, ==, N);
  g_assert_cmpint(dist[q[end - 1]], ==, 11);
}
int distance_to_goal(Cube c) {
  static gsize ready;
  if (g_once_init_enter(&ready)) {
    build();
    g_once_init_leave(&ready, 1);
  }
  c = normalize(c);
  return dist[rank_p(c) * T + rank_t(c)];
}
int choose_move(Cube c, int mode, GRand *r) {
  if (mode == 1)
    return g_rand_int_range(r, 0, 18);
  int best = 100, m = -1, count = 0;
  for (int i = 0; i < 18; i++) {
    Cube y = turn(c, i);
    int s = mode == 2 ? score(y) : distance_to_goal(y);
    if (s < best) {
      best = s;
      m = i;
      count = 1;
    } else if (s == best && mode == 2 && g_rand_int_range(r, 0, ++count) == 0)
      m = i;
  }
  return m;
}
