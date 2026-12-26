// SPDX-License-Identifier: GPL-3.0-or-later
#include "cube.h"
#include <json-glib/json-glib.h>
#include <libsoup/soup.h>
int response_move(const char *text) {
  g_autoptr(JsonParser) parser = json_parser_new();
  if (!json_parser_load_from_data(parser, text, -1, NULL))
    return -1;
  JsonNode *root = json_parser_get_root(parser);
  if (!JSON_NODE_HOLDS_OBJECT(root))
    return -1;
  JsonNode *node =
      json_object_get_member(json_node_get_object(root), "response");
  if (!node || json_node_get_value_type(node) != G_TYPE_STRING)
    return -1;
  g_autofree char *s = g_strdup(json_node_get_string(node));
  return parse(g_strstrip(s));
}
#ifdef TEST
int main(void) {
  g_assert_cmpint(response_move("{\"response\":\" R2 \"}"), ==, 1);
  g_assert_cmpint(response_move("{\"response\":\"U D\"}"), ==, -1);
  g_assert_cmpint(response_move("{}"), ==, -1);
  g_assert_cmpint(response_move("bad"), ==, -1);
}
#else
int ask(Cube c, const char *model, const char *history, GCancellable *cancel) {
  g_autoptr(GString) prompt = g_string_new(
      "Solve this 2x2x2 cube. Return exactly one move: R L U D F B optionally "
      "followed by 2 or apostrophe. Colors named by solved faces. Each corner "
      "slot -> current stickers in same order: ");
  for (int i = 0; i < 8; i++) {
    for (int a = 0; a < 3; a++)
      g_string_append_c(prompt, "RLUDFB"[color(HOME, i, a)]);
    g_string_append_c(prompt, '=');
    for (int a = 0; a < 3; a++)
      g_string_append_c(prompt, "RLUDFB"[color(c, i, a)]);
    g_string_append_c(prompt, ' ');
  }
  g_string_append_printf(prompt, "Move history: %s", history);
  g_autoptr(JsonNode) root = json_node_new(JSON_NODE_OBJECT);
  JsonObject *obj = json_object_new();
  json_node_take_object(root, obj);
  json_object_set_string_member(obj, "model", model);
  json_object_set_boolean_member(obj, "stream", FALSE);
  json_object_set_string_member(obj, "prompt", prompt->str);
  g_autofree char *data = json_to_string(root, FALSE);
  g_autoptr(GBytes) body = g_bytes_new(data, strlen(data));
  g_autoptr(SoupSession) session = soup_session_new();
  soup_session_set_timeout(session, 18000);
  g_autoptr(SoupMessage) msg =
      soup_message_new("POST", "http://127.0.0.1:11434/api/generate");
  soup_message_set_request_body_from_bytes(msg, "application/json", body);
  g_autoptr(GBytes) result =
      soup_session_send_and_read(session, msg, cancel, NULL);
  if (!result || soup_message_get_status(msg) != 200)
    return -1;
  g_autofree char *reply =
      g_strndup(g_bytes_get_data(result, NULL), g_bytes_get_size(result));
  return response_move(reply);
}
#endif
