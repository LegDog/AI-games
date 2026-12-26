// SPDX-License-Identifier: GPL-3.0-or-later
#include "i18n.h"
#include "view.h"
#include <adwaita.h>
#include <math.h>
#include <stdio.h>
int ask(Cube, const char *, const char *, GCancellable *);
static GtkWidget *area, *status, *entry, *model, *record, *mode, *speed, *limit,
    *level, *buttons[12], *info, *window;
static const char *names[] = {"Shuffle", "Apply",  "Restart", "Undo",
                              "Redo",    "Camera", "Hint",    "Begin",
                              "Pause",   "Step",   "Speed",   "Limit"};
static const char *controllers[] = {"Human",   "Random", "Heuristic",
                                    "Optimal", "Ollama", NULL};
static View view, rear;
static Tile dragged;
static GtkWidget *victory, *near_label, *far_label;
static Cube cube, initial;
static GArray *history;
static GRand *rng;
static int cursor, pending = -1, selected = -1, hint = -1, remaining;
static gint64 started, elapsed, animation;
static gboolean running, ready, smoke, translating;
static double progress, yaw, pitch;
static char *input, *settings;
static const char *message = "";
static GCancellable *request;
#define AT(i) g_array_index(history, int, i)
#define MODE ((int)gtk_drop_down_get_selected(GTK_DROP_DOWN(mode)))
#define TEXT(w) gtk_editable_get_text(GTK_EDITABLE(w))
static void update(void) {
  GString *s = g_string_new(NULL);
  for (int i = 0; i < cursor; i++) {
    if (i)
      g_string_append_c(s, ' ');
    g_string_append(s, moves[AT(i)]);
  }
  gtk_editable_set_text(GTK_EDITABLE(record), s->str);
  gtk_editable_set_position(GTK_EDITABLE(record), -1);
  g_string_free(s, TRUE);
  gboolean solved = score(cube) == 0;
  gtk_widget_set_visible(victory, solved);
  if (solved) {
    running = FALSE;
    message = "";
    started = 0;
    if (!smoke) {
      FILE *f = fopen("twisty-cube-history.md", "a");
      if (f) {
        fprintf(f, "- %s | %s | %s | %d moves | %.2f s\n", controllers[MODE],
                input, TEXT(record), cursor, elapsed / 1e6);
        fclose(f);
      }
    }
  }
  gtk_widget_queue_draw(area);
}
static void stop(void) {
  running = FALSE;
  if (request)
    g_cancellable_cancel(request);
  g_clear_object(&request);
  pending = -1;
  hint = -1;
  message = "";
  gtk_widget_queue_draw(area);
}
static void reset(void) {
  stop();
  cursor = 0;
  g_array_set_size(history, 0);
  cube = initial;
  started = elapsed = 0;
  gtk_editable_set_text(GTK_EDITABLE(entry), input);
  update();
}
static void shuffle(void) {
  const int lengths[] = {3, 5, 10, 25};
  g_free(input);
  input =
      scramble(rng, lengths[gtk_drop_down_get_selected(GTK_DROP_DOWN(level))]);
  sequence(&initial, input);
  reset();
}
static void play(int m) {
  if (pending >= 0 || request || !score(cube))
    return;
  if (!started)
    started = g_get_monotonic_time() - elapsed;
  pending = m;
  animation = g_get_monotonic_time();
  progress = 0;
  message = "";
  hint = -1;
}
static void manual(int m) {
  if (!MODE && !running)
    play(m);
}
typedef struct {
  Cube state;
  char *name, *path;
} Query;
static void query_free(gpointer data) {
  Query *q = data;
  g_free(q->name);
  g_free(q->path);
  g_free(q);
}
static void worker(GTask *task, gpointer source, gpointer data,
                   GCancellable *cancel) {
  (void)source;
  Query *q = data;
  g_task_return_int(task, q ? ask(q->state, q->name, q->path, cancel)
                            : distance_to_goal(HOME));
}
static void done(GObject *obj, GAsyncResult *res, gpointer data) {
  (void)obj;
  (void)data;
  GTask *task = G_TASK(res);
  if (!g_task_get_task_data(task)) {
    ready = TRUE;
    return;
  }
  if (g_task_get_cancellable(task) != request)
    return;
  g_clear_object(&request);
  int m = g_task_propagate_int(task, NULL);
  if (m < 0) {
    running = FALSE;
    message = "Model error";
  } else
    play(m);
}
static void step(void) {
  if (request || pending >= 0 || !MODE || !score(cube) || !ready)
    return;
  if (!started)
    started = g_get_monotonic_time() - elapsed;
  if (MODE == 4) {
    request = g_cancellable_new();
    g_autoptr(GTask) task = g_task_new(NULL, request, done, NULL);
    Query *q = g_new0(Query, 1);
    *q = (Query){cube, g_strdup(TEXT(model)), g_strdup(TEXT(record))};
    g_task_set_task_data(task, q, query_free);
    g_task_run_in_thread(task, worker);
  } else
    play(choose_move(cube, MODE, rng));
}
static gboolean tick(gpointer unused) {
  (void)unused;
  gint64 now = g_get_monotonic_time();
  if (started && score(cube))
    elapsed = now - started;
  if (pending >= 0) {
    progress = MIN(1., (now - animation) *
                           gtk_range_get_value(GTK_RANGE(speed)) / 400000.);
    if (progress >= 1) {
      cube = turn(cube, pending);
      g_array_set_size(history, cursor);
      g_array_append_val(history, pending);
      cursor++;
      pending = -1;
      update();
    }
    gtk_widget_queue_draw(area);
  } else if (running && ready && !request) {
    if (remaining-- > 0)
      step();
    else {
      running = FALSE;
      message = "Limit";
    }
  }
  g_autofree char *s = g_strdup_printf(
      "%s  %d    •    %.1f s    •    %s  %d     %s %s", _("Moves"), cursor,
      elapsed / 1e6, _("Optimal"), ready ? distance_to_goal(cube) : -1,
      request    ? "Ollama…"
      : *message ? _(message)
      : running  ? "▶"
                 : "",
      hint < 0 ? "" : moves[hint]);
  gtk_label_set_text(GTK_LABEL(status), s);
  gtk_widget_set_sensitive(buttons[3], cursor > 0);
  gtk_widget_set_sensitive(buttons[4], cursor < (int)history->len);
  gtk_widget_set_sensitive(buttons[6],
                           ready && score(cube) && !running && !request);
  gtk_widget_set_sensitive(buttons[7],
                           MODE && ready && score(cube) && !running);
  gtk_widget_set_sensitive(buttons[8], running || request || pending >= 0);
  gtk_widget_set_sensitive(buttons[9], MODE && ready && score(cube) &&
                                           !running && !request && pending < 0);
  return G_SOURCE_CONTINUE;
}
static void action(GtkButton *b, gpointer data) {
  (void)b;
  int id = GPOINTER_TO_INT(data);
  if (id >= 12) {
    manual(id - 12);
    return;
  }
  if (id == 5) {
    view.yaw = .65;
    view.pitch = .48;
    gtk_widget_queue_draw(area);
    return;
  }
  stop();
  switch (id) {
  case 0:
    shuffle();
    break;
  case 1:
    if (sequence(&initial, TEXT(entry))) {
      g_free(input);
      input = g_strdup(TEXT(entry));
      reset();
    } else
      message = "Invalid moves";
    break;
  case 2:
    reset();
    break;
  case 3:
    if (cursor) {
      int m = AT(cursor - 1);
      cursor--;
      cube = turn(cube, m / 3 * 3 + 2 - m % 3);
      update();
    }
    break;
  case 4:
    if (cursor < (int)history->len) {
      cube = turn(cube, AT(cursor));
      cursor++;
      update();
    }
    break;
  case 6:
    if (ready && score(cube)) {
      hint = choose_move(cube, 3, rng);
      message = "Hint";
    }
    break;
  case 7:
    running = MODE && score(cube);
    remaining = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(limit));
    break;
  case 9:
    step();
    break;
  }
}
static void draw(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer data) {
  (void)a;
  (void)data;
  render_pair(&view, &rear, cr, w, h, cube, pending,
              progress * progress * (3 - 2 * progress));
}
static void drag(GtkGestureDrag *g, double x, double y, gpointer data) {
  (void)g;
  (void)data;
  gtk_widget_grab_focus(area);
  View *camera = x < gtk_widget_get_width(area) / 2 ? &view : &rear;
  selected = hit(camera, x, y);
  if (selected >= 0)
    dragged = camera->tiles[selected];
  yaw = view.yaw;
  pitch = view.pitch;
}
static void motion(GtkGestureDrag *g, double x, double y, gpointer data) {
  (void)g;
  (void)data;
  if (selected < 0) {
    view.yaw = yaw + x * .01;
    view.pitch = pitch + y * .01;
    gtk_widget_queue_draw(area);
  }
}
static void release(GtkGestureDrag *g, double x, double y, gpointer data) {
  (void)g;
  (void)data;
  if (selected >= 0 && hypot(x, y) > 12)
    manual(swipe(dragged, x, y));
}
static gboolean key(GtkEventControllerKey *e, guint k, guint code,
                    GdkModifierType mods, gpointer data) {
  (void)e;
  (void)code;
  (void)data;
  for (int i = 0; i < 18; i += 3)
    if (gdk_keyval_to_upper(k) == (guint)moves[i][0]) {
      manual(i + ((mods & GDK_SHIFT_MASK) ? 2 : 0));
      return TRUE;
    }
  return FALSE;
}
static GtkWidget *add(GtkWidget *box, GtkWidget *w) {
  gtk_box_append(GTK_BOX(box), w);
  return w;
}
static GtkWidget *row(GtkWidget *box) {
  GtkWidget *r = add(box, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5));
  gtk_widget_set_halign(r, GTK_ALIGN_CENTER);
  return r;
}
static void button(GtkWidget *r, int id) {
  GtkWidget *b = add(
      r, gtk_button_new_with_label(id >= 12 ? moves[id - 12] : _(names[id])));
  gtk_widget_set_focus_on_click(b, FALSE);
  if (id < 12)
    buttons[id] = b;
  g_signal_connect(b, "clicked", G_CALLBACK(action), GINT_TO_POINTER(id));
}
static void changed(GObject *o, GParamSpec *p, gpointer data) {
  (void)o;
  (void)p;
  (void)data;
  if (translating)
    return;
  stop();
  gtk_widget_set_visible(model, MODE == 4);
}
static void language(GObject *o, GParamSpec *p, gpointer data) {
  (void)p;
  (void)data;
  if (o) {
    i18n_set_language(gtk_drop_down_get_selected(GTK_DROP_DOWN(o)));
    i18n_save(settings, NULL);
  }
  for (int i = 0; i < 10; i++)
    gtk_button_set_label(GTK_BUTTON(buttons[i]), _(names[i]));
  for (int i = 10; i < 12; i++)
    gtk_label_set_text(GTK_LABEL(buttons[i]), _(names[i]));
  gtk_label_set_text(GTK_LABEL(victory), _("✓ Cube solved!"));
  gtk_label_set_text(GTK_LABEL(near_label), _("Near side"));
  gtk_label_set_text(GTK_LABEL(far_label), _("Far side"));
  gtk_label_set_text(GTK_LABEL(info),
                     _("Drag a sticker to turn • Drag outside to orbit"));
  translating = TRUE;
  guint difficulty = gtk_drop_down_get_selected(GTK_DROP_DOWN(level));
  const char *labels[] = {"Beginner", "Easy", "Medium", "Hard"};
  const int lengths[] = {3, 5, 10, 25};
  GtkStringList *levels = gtk_string_list_new(NULL);
  for (int i = 0; i < 4; i++) {
    g_autofree char *text =
        g_strdup_printf("%s · %d", _(labels[i]), lengths[i]);
    gtk_string_list_append(levels, text);
  }
  gtk_drop_down_set_model(GTK_DROP_DOWN(level), G_LIST_MODEL(levels));
  gtk_drop_down_set_selected(GTK_DROP_DOWN(level), difficulty);
  g_object_unref(levels);
  guint old = MODE;
  GtkStringList *list = gtk_string_list_new(NULL);
  for (int i = 0; i < 5; i++)
    gtk_string_list_append(list, _(controllers[i]));
  gtk_drop_down_set_model(GTK_DROP_DOWN(mode), G_LIST_MODEL(list));
  gtk_drop_down_set_selected(GTK_DROP_DOWN(mode), old);
  g_object_unref(list);
  translating = FALSE;
}
static gboolean check_ui(gpointer data) {
  if (!ready || !view.count)
    return G_SOURCE_CONTINUE;
  manual(0);
  g_assert_cmpint(pending, ==, 0);
  reset();
  g_assert_cmpint(pending, ==, -1);
  g_assert_cmpint(score(cube), >, 0);
  g_assert_false(gtk_widget_get_visible(victory));
  initial = turn(HOME, 2);
  reset();
  manual(0);
  animation -= G_USEC_PER_SEC;
  tick(NULL);
  g_assert_true(gtk_widget_get_visible(victory));
  action(NULL, GINT_TO_POINTER(3));
  g_assert_false(gtk_widget_get_visible(victory));
  action(NULL, GINT_TO_POINTER(4));
  g_assert_true(gtk_widget_get_visible(victory));
  g_application_quit(data);
  return G_SOURCE_REMOVE;
}
static void activate(GtkApplication *app, gpointer data) {
  (void)data;
  if (window) {
    gtk_window_present(GTK_WINDOW(window));
    return;
  }
  window = adw_application_window_new(app);
  gtk_window_set_title(GTK_WINDOW(window), "Twisty Cube · 2×2×2");
  gtk_window_set_default_size(GTK_WINDOW(window), 860, 760);
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  adw_application_window_set_content(ADW_APPLICATION_WINDOW(window), box);
  add(box, adw_header_bar_new());
  GtkWidget *r = row(box);
  level = add(r, gtk_drop_down_new_from_strings(
                     (const char *[]){"3", "5", "10", "25", NULL}));
  button(r, 0);
  entry = add(r, gtk_entry_new());
  gtk_widget_set_size_request(entry, 280, -1);
  button(r, 1);
  button(r, 2);
  GtkWidget *lang = add(r, gtk_drop_down_new_from_strings((const char *[]){
                               "Auto", "EN", "PT", "ES", "IT", NULL}));
  gtk_drop_down_set_selected(GTK_DROP_DOWN(lang), i18n_selection());
  status = add(box, gtk_label_new(NULL));
  gtk_widget_add_css_class(status, "title-3");
  victory = add(box, gtk_label_new(NULL));
  gtk_widget_add_css_class(victory, "title-1");
  gtk_widget_add_css_class(victory, "success");
  GtkWidget *labels = add(box, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0));
  gtk_box_set_homogeneous(GTK_BOX(labels), TRUE);
  near_label = add(labels, gtk_label_new(NULL));
  far_label = add(labels, gtk_label_new(NULL));
  area = add(box, gtk_drawing_area_new());
  gtk_widget_set_vexpand(area, TRUE);
  gtk_widget_set_size_request(area, 260, 260);
  gtk_widget_set_focusable(area, TRUE);
  gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(area), draw, NULL, NULL);
  GtkGesture *g = gtk_gesture_drag_new();
  g_signal_connect(g, "drag-begin", G_CALLBACK(drag), NULL);
  g_signal_connect(g, "drag-update", G_CALLBACK(motion), NULL);
  g_signal_connect(g, "drag-end", G_CALLBACK(release), NULL);
  gtk_widget_add_controller(area, GTK_EVENT_CONTROLLER(g));
  GtkEventController *keys = gtk_event_controller_key_new();
  g_signal_connect(keys, "key-pressed", G_CALLBACK(key), NULL);
  gtk_widget_add_controller(area, keys);
  info = add(box, gtk_label_new(NULL));
  for (int j = 0; j < 2; j++) {
    r = row(box);
    for (int i = 0; i < 9; i++)
      button(r, 12 + j * 9 + i);
  }
  r = row(box);
  for (int i = 3; i < 7; i++)
    button(r, i);
  record = add(r, gtk_entry_new());
  gtk_editable_set_editable(GTK_EDITABLE(record), FALSE);
  gtk_widget_set_size_request(record, 280, -1);
  r = row(box);
  mode = add(r, gtk_drop_down_new_from_strings(controllers));
  model = add(r, gtk_entry_new());
  gtk_editable_set_text(GTK_EDITABLE(model), "llama3.2");
  gtk_widget_set_visible(model, FALSE);
  for (int i = 7; i < 10; i++)
    button(r, i);
  r = row(box);
  buttons[10] = add(r, gtk_label_new(NULL));
  speed =
      add(r, gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 1, 10, 1));
  gtk_widget_set_size_request(speed, 180, -1);
  buttons[11] = add(r, gtk_label_new(NULL));
  limit = add(r, gtk_spin_button_new_with_range(1, 10000, 1));
  gtk_spin_button_set_value(GTK_SPIN_BUTTON(limit), 100);
  gtk_widget_set_margin_bottom(r, 12);
  language(NULL, NULL, NULL);
  g_signal_connect(mode, "notify::selected", G_CALLBACK(changed), NULL);
  g_signal_connect(lang, "notify::selected", G_CALLBACK(language), NULL);
  action(NULL, GINT_TO_POINTER(5));
  shuffle();
  gtk_window_present(GTK_WINDOW(window));
  gtk_widget_grab_focus(area);
  g_autoptr(GTask) task = g_task_new(NULL, NULL, done, NULL);
  g_task_run_in_thread(task, worker);
  g_timeout_add(16, tick, NULL);
  if (smoke)
    g_timeout_add(100, check_ui, app);
}
int main(int argc, char **argv) {
  smoke = g_getenv("CUBE_UI_TEST") != NULL;
  settings = g_build_filename(g_get_user_config_dir(), "ai-games",
                              "twisty-cube.ini", NULL);
  i18n_load(settings, NULL);
  history = g_array_new(FALSE, FALSE, sizeof(int));
  rng = g_rand_new();
  g_autoptr(AdwApplication) app = adw_application_new(
      "io.github.aigames.TwistyCube", G_APPLICATION_NON_UNIQUE);
  g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
  int rc = g_application_run(G_APPLICATION(app), argc, argv);
  if (request)
    g_cancellable_cancel(request);
  return rc;
}
