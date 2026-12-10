#include <gio/gio.h>
#include <glib.h>
#include <string.h>

#include "utils.h"

G_DEFINE_QUARK(emoji_find_error_quark, emoji_find_error)
G_DEFINE_QUARK(emoji_run_error_quark, emoji_run_error)

GStrv find_data_dirs(void) {
  g_autoptr(GStrvBuilder) builder = g_strv_builder_new();
  g_strv_builder_add(builder, g_get_user_data_dir());
  // NOTE: Glib 2.70 got g_strv_builder_addv().
  for (const char *const *dir = g_get_system_data_dirs(); *dir != NULL; dir++) {
    g_strv_builder_add(builder, *dir);
  }
  return g_strv_builder_end(builder);
}

gboolean find_data_file_in(const char *const *data_dirs, const char *basename,
                           char **path, GError **error) {
  g_assert(data_dirs != NULL);
  g_autoptr(GString) paths = g_string_new("");

  for (const char *const *dir = data_dirs; *dir != NULL; dir++) {
    g_autofree char *current_path =
        g_build_filename(*dir, "rofi-emoji", basename, NULL);

    if (g_file_test(current_path, G_FILE_TEST_IS_REGULAR)) {
      *path = g_steal_pointer(&current_path);
      g_clear_error(error);
      return TRUE;
    }

    if (paths->len > 0) {
      g_string_append_c(paths, '\n');
    }
    g_string_append(paths, current_path);
  }

  g_autofree char *display_name = g_filename_display_name(basename);
  g_set_error(error, EMOJI_FIND_ERROR, 0,
              "<tt>%s</tt> could not be find in any of the directories:\n%s",
              display_name, paths->str);

  *path = NULL;
  return FALSE;
}

gboolean find_clipboard_adapter(const char *name, char **adapter,
                                GError **error) {
  g_auto(GStrv) data_dirs = find_data_dirs();
  if (!find_data_file_in((const char *const *)data_dirs, name, adapter,
                         error)) {
    g_prefix_error(error, "Failed to find clipboard adapter:");
    g_clear_pointer(adapter, g_free);
    return FALSE;
  }

  return TRUE;
}

gboolean run_clipboard_adapter(const char *adapter, const char *action,
                               const char *text, GError **error) {
  g_autoptr(GSubprocess) proc = g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE,
                                                 error, adapter, action, NULL);
  if (proc == NULL) {
    return FALSE;
  }

  if (!g_subprocess_communicate_utf8(proc, text, NULL, NULL, NULL, error)) {
    return FALSE;
  }

  if (!g_subprocess_get_successful(proc)) {
    if (g_subprocess_get_if_exited(proc)) {
      g_set_error(error, EMOJI_RUN_ERROR, 0, "clipboard-adapter exited with %d",
                  g_subprocess_get_exit_status(proc));
    } else if (g_subprocess_get_if_signaled(proc)) {
      g_set_error(error, EMOJI_RUN_ERROR, 0,
                  "clipboard-adapter was terminated by signal %s",
                  g_strsignal(g_subprocess_get_term_sig(proc)));
    } else {
      g_set_error(error, EMOJI_RUN_ERROR, 0,
                  "clipboard-adapter did not exit cleanly");
    }
    return FALSE;
  }

  return TRUE;
}

char *capitalize(char *text) {
  if (text && text[0] != '\0') {
    text[0] = g_ascii_toupper(text[0]);
  }
  return text;
}

static void append_word(GString *builder, const char prefix,
                        const char *prefixed_word) {
  g_assert(builder != NULL && prefixed_word != NULL);

  const char *stripped = prefixed_word;
  while (stripped[0] == prefix) {
    stripped++;
  }

  size_t len = strlen(stripped);

  // Input word was just the prefix character (possibly repeated).
  if (len == 0) {
    return;
  }

  // Add a space if this is not the first word.
  if (builder->len > 0) {
    g_string_append_c(builder, ' ');
  }

  // Append len to avoid the extra NUL character.
  g_string_append_len(builder, stripped, len);
}

void tokenize_search(const char *input, char **query, char **group_query,
                     char **subgroup_query) {
  g_autoptr(GString) query_builder = g_string_new("");
  g_autoptr(GString) group_builder = g_string_new("");
  g_autoptr(GString) subgroup_builder = g_string_new("");

  g_auto(GStrv) words = g_strsplit_set(input, " \t\n", -1);
  for (guint i = 0; words[i] != NULL; i++) {
    char *word = words[i];
    switch (word[0]) {
    case '@':
      append_word(group_builder, '@', word);
      break;
    case '#':
      append_word(subgroup_builder, '#', word);
      break;
    default:
      append_word(query_builder, ' ', word);
    }
  }

  *query = g_string_free(g_steal_pointer(&query_builder), FALSE);

  if (group_builder->len > 0) {
    *group_query = g_string_free(g_steal_pointer(&group_builder), FALSE);
  } else {
    *group_query = NULL;
  }

  if (subgroup_builder->len > 0) {
    *subgroup_query = g_string_free(g_steal_pointer(&subgroup_builder), FALSE);
  } else {
    *subgroup_query = NULL;
  }
}

char *codepoint(const char *bytes) {
  g_autoptr(GString) str = g_string_new("");

  while (bytes[0] != '\0') {
    if (str->len > 0) {
      g_string_append(str, " ");
    }

    gunichar c = g_utf8_get_char_validated(bytes, -1);
    if (c == (gunichar)-1) { // Not valid
      g_string_append(str, "U+INVALID");
    } else if (c == (gunichar)-2) { // Incomplete
      g_string_append(str, "U+INCOMPLETE");
    } else {
      g_string_append_printf(str, "U+%04X", c);
    }
    bytes = g_utf8_find_next_char(bytes, NULL);
  }

  return g_string_free(g_steal_pointer(&str), FALSE);
}
