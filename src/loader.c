#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "loader.h"
#include "utils.h"

G_DEFINE_QUARK(emoji_loader_error_quark, emoji_loader_error)

static void array_emoji_free_item(gpointer item) { emoji_free(item); }

gboolean read_emojis_from_file(const char *path, GPtrArray **emojis,
                               GError **error) {
  FILE *file = fopen(path, "r");
  if (!file) {
    g_autofree char *display_name = g_filename_display_name(path);
    g_set_error(error, EMOJI_LOADER_ERROR, 0, "Failed to open file %s: %s",
                display_name, g_strerror(errno));
    return FALSE;
  }

  // Start with a reasonable buffer sizes.
  GPtrArray *list = g_ptr_array_new_full(8192, array_emoji_free_item);
  size_t line_capacity = 512;
  // note: not autofree because using malloc (getline expects a malloced buffer
  // it can resize)
  char *line = malloc(line_capacity);

  if (line == NULL) {
    fclose(file);
    g_set_error(error, EMOJI_LOADER_ERROR, 0, "Failed to allocate memory");
    return FALSE;
  }

  size_t line_number = 0;
  ssize_t nread = -1;
  while ((nread = getline(&line, &line_capacity, file)) != -1) {
    line_number++;
    g_autoptr(Emoji) emoji = NULL;
    if (!parse_emoji_from_line(line, &emoji, error)) {
      g_prefix_error(error, "Failed to parse emoji line %ld: ", line_number);
      break;
    }
    g_ptr_array_add(list, g_steal_pointer(&emoji));
  }
  fclose(file);

  free(line);

  *emojis = list;
  return TRUE;
}

/**
 * Modifies the input string in-place and returns the pointer again to allow
 * chaining.
 */
static char *strip_and_capitalize(char *str) {
  return capitalize(g_strstrip(str));
}

static char **build_keyword_list(const char *keywords_str, const char *name) {
  // Build keyword list. Skip entries that are identical to the name as they
  // will just be redundant.
  g_autofree char *name_casefold = g_utf8_casefold(name, -1);
  g_autoptr(GStrvBuilder) builder = g_strv_builder_new();
  g_auto(GStrv) keywords = g_strsplit(keywords_str, "|", -1);

  for (size_t i = 0; keywords[i] != NULL; i++) {
    char *keyword = keywords[i];
    strip_and_capitalize(keyword);
    g_autofree char *keyword_casefold = g_utf8_casefold(keyword, -1);

    if (strcmp(name_casefold, keyword_casefold) != 0) {
      g_strv_builder_add(builder, keyword);
    }
  }

  return g_strv_builder_end(builder);
}

gboolean parse_emoji_from_line(const char *line, Emoji **emoji,
                               GError **error) {
  g_auto(GStrv) fields = g_strsplit(line, "\t", -1);

  if (g_strv_length(fields) < 4) {
    g_set_error(error, EMOJI_LOADER_ERROR, 0,
                "Line has too few fields (expected at least 4)");
    return FALSE;
  }

  if (g_strv_length(fields) > 5) {
    g_set_error(error, EMOJI_LOADER_ERROR, 0,
                "Line has too many fields (expected at most 5)");
    return FALSE;
  }

  // Steal the contents of the fields array.
  char *bytes = g_strstrip(fields[0]);
  char *group = strip_and_capitalize(fields[1]);
  char *subgroup = strip_and_capitalize(fields[2]);
  char *name = strip_and_capitalize(fields[3]);
  g_autofree char *keywords_str = fields[4];
  char **keywords =
      keywords_str ? build_keyword_list(keywords_str, name) : NULL;

  g_clear_pointer(&fields,
                  g_free); // Don't free the contents; we stole them above.

  *emoji = emoji_new_owned(bytes, name, group, subgroup, keywords);

  return TRUE;
}
