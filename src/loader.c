#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "loader.h"
#include "utils.h"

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

GPtrArray *read_emojis_from_file(const char *path) {
  FILE *file = fopen(path, "r");
  if (!file) {
    return NULL;
  }

  // Start with a reasonable buffer sizes.
  GPtrArray *list = g_ptr_array_new_full(8192, array_emoji_free_item);
  size_t line_capacity = 512;
  // note: not autofree because using malloc (getline expects a malloced buffer
  // it can resize)
  char *line = malloc(line_capacity);

  if (line == NULL) {
    fclose(file);
    return NULL;
  }

  ssize_t nread = -1;
  while ((nread = getline(&line, &line_capacity, file)) != -1) {
    Emoji *emoji = parse_emoji_from_line(line);
    if (emoji == NULL) {
      break;
    }
    g_ptr_array_add(list, emoji);
  }
  fclose(file);

  free(line);
  return list;
}

static void strip_and_capitalize(char *str) {
  g_strstrip(str);
  capitalize(str);
}

static gboolean scan_line(const char *line, char **bytes, char **name,
                          char **group, char **subgroup, char **keywords) {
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
    return FALSE;
  }
  g_strstrip(bytes_str);

  cursor = scan_until('\t', cursor, &group_str);
  if (group_str == NULL) {
    return FALSE;
  }
  strip_and_capitalize(group_str);

  cursor = scan_until('\t', cursor, &subgroup_str);
  if (subgroup_str == NULL) {
    return FALSE;
  }
  strip_and_capitalize(subgroup_str);

  cursor = scan_until('\t', cursor, &name_str);
  if (name_str == NULL) {
    return FALSE;
  }
  strip_and_capitalize(name_str);

  cursor = scan_until('\n', cursor, &keywords_str);
  if (keywords_str == NULL) {
    return FALSE;
  }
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

Emoji *parse_emoji_from_line(const char *line) {
  g_autofree char *bytes = NULL;
  g_autofree char *group = NULL;
  g_autofree char *subgroup = NULL;
  g_autofree char *name = NULL;
  g_autofree char *keywords_str = NULL;

  if (!scan_line(line, &bytes, &name, &group, &subgroup, &keywords_str)) {
    return NULL;
  }

  char **keywords = build_keyword_list(keywords_str, name);
  Emoji *emoji = emoji_new_owned(
      g_steal_pointer(&bytes), g_steal_pointer(&name), g_steal_pointer(&group),
      g_steal_pointer(&subgroup), keywords);
  return emoji;
}
