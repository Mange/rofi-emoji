#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "loader.h"
#include "utils.h"

G_DEFINE_QUARK(emoji_loader_error_quark, emoji_loader_error)

// Copies the text from the `input` string up until (but not including) the
// next `until` character into a newly allocated buffer at `result`. You need
// to free `result` when you are done with it.
//
// Returns the position in the input string after the `until` character.
//
// If `until` could not be found in `string`, it will not advance and `result`
// will be set to `NULL`.
const char *scan_until(const char until, const char *input, char **result) {
  const char *index = strchr(input, until);

  if (index == NULL) {
    *result = NULL;
    return input;
  }

  ptrdiff_t length = (index - input);
  *result = g_strndup(input, length);

  // Advance input to character after the `until` character.
  return index + 1;
}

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

static void strip_and_capitalize(char *str) {
  g_strstrip(str);
  capitalize(str);
}

static gboolean scan_line(const char *line, char **bytes, char **name,
                          char **group, char **subgroup, char **keywords,
                          GError **error) {
  // If something failed, then all outputs should be null.
  *bytes = NULL;
  *group = NULL;
  *subgroup = NULL;
  *name = NULL;
  *keywords = NULL;

  // Each line in the file has this format:
  // [bytes]\t[group]\t[subgroup]\t[keywords_str]
  const char *cursor = line;

  g_autofree char *bytes_str = NULL;
  g_autofree char *group_str = NULL;
  g_autofree char *subgroup_str = NULL;
  g_autofree char *name_str = NULL;
  g_autofree char *keywords_str = NULL;

  cursor = scan_until('\t', cursor, &bytes_str);
  if (bytes_str == NULL) {
    g_set_error(error, EMOJI_LOADER_ERROR, 0, "missing bytes field");
    return FALSE;
  }
  g_strstrip(bytes_str);

  cursor = scan_until('\t', cursor, &group_str);
  if (group_str == NULL) {
    g_set_error(error, EMOJI_LOADER_ERROR, 0, "missing group field");
    return FALSE;
  }
  strip_and_capitalize(group_str);

  cursor = scan_until('\t', cursor, &subgroup_str);
  if (subgroup_str == NULL) {
    g_set_error(error, EMOJI_LOADER_ERROR, 0, "missing subgroup field");
    return FALSE;
  }
  strip_and_capitalize(subgroup_str);

  cursor = scan_until('\t', cursor, &name_str);
  if (name_str == NULL) {
    g_set_error(error, EMOJI_LOADER_ERROR, 0, "missing name field");
    return FALSE;
  }
  strip_and_capitalize(name_str);

  keywords_str = g_strdup(cursor);
  g_strstrip(keywords_str);

  *bytes = g_steal_pointer(&bytes_str);
  *group = g_steal_pointer(&group_str);
  *subgroup = g_steal_pointer(&subgroup_str);
  *name = g_steal_pointer(&name_str);
  *keywords = g_steal_pointer(&keywords_str);

  return TRUE;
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
  g_autofree char *bytes = NULL;
  g_autofree char *group = NULL;
  g_autofree char *subgroup = NULL;
  g_autofree char *name = NULL;
  g_autofree char *keywords_str = NULL;

  if (!scan_line(line, &bytes, &name, &group, &subgroup, &keywords_str,
                 error)) {
    return FALSE;
  }

  char **keywords = build_keyword_list(keywords_str, name);
  *emoji = emoji_new_owned(g_steal_pointer(&bytes), g_steal_pointer(&name),
                           g_steal_pointer(&group), g_steal_pointer(&subgroup),
                           keywords);

  return TRUE;
}
