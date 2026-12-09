#include <gio/gio.h>
#include <glib.h>
#include <string.h>

#include "utils.h"

G_DEFINE_QUARK(emoji_find_error_quark, emoji_find_error)
G_DEFINE_QUARK(emoji_run_error_quark, emoji_run_error)

FindDataFileResult find_data_file(const char *basename, char **path) {
  const char *const *data_dirs = g_get_system_data_dirs();
  return find_data_file_in(data_dirs, basename, path);
}

FindDataFileResult find_data_file_in(const char *const *data_dirs,
                                     const char *basename, char **path) {
  if (data_dirs == NULL) {
    return CANNOT_DETERMINE_PATH;
  }

  // Store first path in case file cannot be found; this path will then be the
  // path reported to the user in the error message.
  g_autofree char *first_path = NULL;

  int index = 0;
  char const *data_dir = data_dirs[index];
  while (1) {
    g_autofree char *current_path =
        g_build_filename(data_dir, "rofi-emoji", basename, NULL);

    if (current_path == NULL) {
      return CANNOT_DETERMINE_PATH;
    }

    if (g_file_test(current_path,
                    (G_FILE_TEST_EXISTS | G_FILE_TEST_IS_REGULAR))) {
      *path = g_steal_pointer(&current_path);
      return SUCCESS;
    }

    if (first_path == NULL) {
      first_path = g_steal_pointer(&current_path);
    }

    index += 1;
    data_dir = data_dirs[index];
    if (data_dir == NULL) {
      break;
    }
  }

  *path = g_steal_pointer(&first_path);
  return NOT_A_FILE;
}

int find_clipboard_adapter(const char *name, char **adapter, GError **error) {
  FindDataFileResult result = find_data_file(name, adapter);

  if (result == SUCCESS) {
    return TRUE;
  }

  if (result == CANNOT_DETERMINE_PATH) {
    g_set_error(error, EMOJI_FIND_ERROR, CANNOT_DETERMINE_PATH,
                "The path could not be determined");
  } else if (result == NOT_A_FILE) {
    g_autofree char *path = g_filename_display_name(*adapter);
    g_set_error(error, EMOJI_FIND_ERROR, NOT_A_FILE,
                "<tt>%s</tt> is not a file\nAlso searched in every path in "
                "<tt>$XDG_DATA_DIRS</tt>.",
                path);
  } else {
    g_set_error(error, EMOJI_FIND_ERROR, result, "Unexpected error");
  }

  g_clear_pointer(adapter, g_free);
  return FALSE;
}

int run_clipboard_adapter(const char *adapter, const char *action,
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
      g_set_error(error, EMOJI_RUN_ERROR, RUN_EXIT_ERROR,
                  "clipboard-adapter exited with %d",
                  g_subprocess_get_exit_status(proc));
    } else if (g_subprocess_get_if_signaled(proc)) {
      g_set_error(error, EMOJI_RUN_ERROR, RUN_EXIT_ERROR,
                  "clipboard-adapter was terminated by signal %s",
                  g_strsignal(g_subprocess_get_term_sig(proc)));
    } else {
      g_set_error(error, EMOJI_RUN_ERROR, RUN_EXIT_ERROR,
                  "clipboard-adapter did not exit cleanly");
    }
    return FALSE;
  }

  return TRUE;
}

/*
 * Makes the first ASCII character in the string uppercase by modifying it
 * in-place.
 *
 * Does nothing on NULL values or empty strings.
 */
void capitalize(char *text) {
  if (text == NULL || *text == '\0') {
    return;
  }

  text[0] = g_ascii_toupper(text[0]);
}

static void append_word(GString *builder, const char prefix,
                        const char *prefixed_word) {
  g_assert(builder != NULL && prefixed_word != NULL);

  const char *stripped = prefixed_word;
  while (stripped[0] == prefix) {
    stripped++;
  }

  unsigned long len = strlen(stripped);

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
  int added = 0;
  g_autoptr(GString) str = g_string_new("");

  while (bytes[0] != '\0') {
    if (added > 0) {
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
    added++;
    bytes = g_utf8_find_next_char(bytes, NULL);
  }

  return g_string_free(g_steal_pointer(&str), FALSE);
}
