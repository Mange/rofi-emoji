#include <errno.h>
#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "loader.h"
#include "utils.h"

G_DEFINE_QUARK(emoji_find_error, emoji_find_error);
G_DEFINE_QUARK(emoji_run_error, emoji_run_error);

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
  GPid child_pid;
  gint child_stdin;
  int spawn_result = g_spawn_async_with_pipes_and_fds(
      /* working_directory */ NULL,
      /* argv */ (const char *[]){adapter, action, NULL},
      /* envp */ NULL,

      // G_SPAWN_DO_NOT_REAP_CHILD allows us to call waitpid and get the staus
      // code.
      /* flags */ (G_SPAWN_DEFAULT | G_SPAWN_DO_NOT_REAP_CHILD),

      /* child_setup */ NULL,
      /* user_data */ NULL,
      /* stdin_fd */ -1,
      /* stdout_fd */ -1,
      /* stderr_fd */ -1,
      /* source_fds */ NULL,
      /* target_fds */ NULL,
      /* n_fds */ 0,
      /* child_pid */ &child_pid,
      /* standard_input */ &child_stdin,
      /* standard_output */ NULL,
      /* standard_error */ NULL,
      /* error */ error);

  if (!spawn_result) {
    return FALSE;
  }

  FILE *child_stream;
  child_stream = fdopen(child_stdin, "ab");
  if (child_stream) {
    fprintf(child_stream, "%s", text);
    fclose(child_stream);
  } else {
    close(child_stdin);
  }

  // Always wait for the child process and clean it up, even if stdin failed to
  // open.
  int raw_status = -1;
  pid_t wait_result = waitpid(child_pid, &raw_status, 0);
  g_spawn_close_pid(child_pid);

  if (child_stream == NULL) {
    g_set_error(error, EMOJI_RUN_ERROR, RUN_IO_ERROR,
                "Failed to open child's stdin: %s", g_strerror(errno));
    return FALSE;
  }

  if (wait_result < 0) {
    g_set_error(error, EMOJI_RUN_ERROR, RUN_IO_ERROR,
                "Failed to wait for child process (PID %i): %s", child_pid,
                g_strerror(errno));
    return FALSE;
  }

  if (WIFSIGNALED(raw_status)) {
    g_set_error(error, EMOJI_RUN_ERROR, RUN_TERMINATED_BY_SIGNAL,
                "clipboard-adapter was terminated by signal %d",
                WTERMSIG(raw_status));
    return FALSE;
  }

  if (!WIFEXITED(raw_status) || WEXITSTATUS(raw_status) != 0) {
    g_set_error(error, EMOJI_RUN_ERROR, RUN_EXITED_WITH_NONZERO_STATUS,
                "clipboard-adapter exited with %d", WEXITSTATUS(raw_status));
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

void append(char **dest, const char *addition) {
  if (*dest == NULL) {
    *dest = g_strdup(addition);
    return;
  }

  char *new = g_strconcat(*dest, addition, NULL);

  g_free(*dest);
  *dest = new;
}

void appendn(char **dest, const char *addition, int n) {
  if (*dest == NULL) {
    *dest = g_strndup(addition, n);
    return;
  }

  g_autofree char *substr = g_strndup(addition, n);
  char *new = g_strconcat(*dest, substr, NULL);

  g_free(*dest);
  *dest = new;
}

void replace(char **dest, const char *replacement) {
  g_clear_pointer(dest, g_free);

  if (replacement != NULL) {
    *dest = g_strdup(replacement);
  }
}

void replacen(char **dest, const char *replacement, int n) {
  g_clear_pointer(dest, g_free);

  if (replacement != NULL) {
    *dest = g_strndup(replacement, n);
  }
}

void tokenize_search(const char *input, char **query, char **group_query,
                     char **subgroup_query) {
  *query = NULL;
  *group_query = NULL;
  *subgroup_query = NULL;

  const char *current = input;

  while (*current != '\0') {
    const char *index = strchr(current, ' ');

    if (index == NULL) {
      // No more spaces, so rest of input is a single word.
      switch (current[0]) {
      case '@':
        if (strlen(current) > 1) {
          replace(group_query, current + 1);
        } else {
          replace(group_query, NULL);
        }
        break;
      case '#':
        if (strlen(current) > 1) {
          replace(subgroup_query, current + 1);
        } else {
          replace(subgroup_query, NULL);
        }
        break;
      default:
        append(query, current);
      }
      break;
    }

    int length = (index - current);

    switch (current[0]) {
    case '@':
      if (length > 1) {
        replacen(group_query, current + 1, length - 1);
      } else {
        replace(group_query, NULL);
      }
      break;
    case '#':
      if (length > 1) {
        replacen(subgroup_query, current + 1, length - 1);
      } else {
        replace(subgroup_query, NULL);
      }
      break;
    default:
      // Add one extra length for the space
      appendn(query, current, length + 1);
    }

    // Skip ahead to after the space
    current = index + 1;
  }

  // Query must always be something
  if (*query == NULL) {
    *query = g_strdup("");
  } else {
    g_strstrip(*query);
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
