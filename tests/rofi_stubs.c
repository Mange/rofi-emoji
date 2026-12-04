// Stand-ins for rofi's helper functions, for use in tests.
//
// Rofi does not ship a library; these helpers live inside the `rofi`
// executable and are only resolved when rofi loads the plugin. Test programs
// therefore cannot link the real implementations, so this file provides small
// glib-only versions that mimic rofi's behavior closely enough for testing.

#include <glib.h>
#include <stdarg.h>
#include <string.h>

#include <rofi/helper.h>
#include <rofi/rofi-types.h>

rofi_int_matcher **helper_tokenize(const char *input, int case_sensitive) {
  if (input == NULL) {
    return NULL;
  }

  char **parts = g_strsplit_set(input, " \t\n", -1);
  GPtrArray *tokens = g_ptr_array_new();

  for (char **part = parts; *part != NULL; part++) {
    const char *text = *part;
    if (text[0] == '\0') {
      continue;
    }

    gboolean invert = FALSE;
    if (text[0] == '-' && text[1] != '\0') {
      invert = TRUE;
      text++;
    }

    char *escaped = g_regex_escape_string(text, -1);
    GRegexCompileFlags flags = case_sensitive ? 0 : G_REGEX_CASELESS;

    rofi_int_matcher *matcher = g_new0(rofi_int_matcher, 1);
    matcher->regex = g_regex_new(escaped, flags, 0, NULL);
    matcher->invert = invert;
    g_free(escaped);

    g_ptr_array_add(tokens, matcher);
  }

  g_strfreev(parts);

  if (tokens->len == 0) {
    g_ptr_array_free(tokens, TRUE);
    return NULL;
  }

  g_ptr_array_add(tokens, NULL);
  return (rofi_int_matcher **)g_ptr_array_free(tokens, FALSE);
}

void helper_tokenize_free(rofi_int_matcher **tokens) {
  if (tokens == NULL) {
    return;
  }

  for (rofi_int_matcher **token = tokens; *token != NULL; token++) {
    g_regex_unref((*token)->regex);
    g_free(*token);
  }
  g_free(tokens);
}

int helper_token_match(rofi_int_matcher *const *tokens, const char *input) {
  if (tokens == NULL) {
    return TRUE;
  }

  for (rofi_int_matcher *const *token = tokens; *token != NULL; token++) {
    gboolean matched = g_regex_match((*token)->regex, input, 0, NULL);
    if (matched == (*token)->invert) {
      return FALSE;
    }
  }
  return TRUE;
}

// Returns the length of a `{key}` placeholder at the start of `str`, or 0 if
// there is none.
static size_t placeholder_length(const char *str) {
  if (str[0] != '{') {
    return 0;
  }

  size_t i = 1;
  while (g_ascii_isalnum(str[i]) || str[i] == '_' || str[i] == '-') {
    i++;
  }

  if (i > 1 && str[i] == '}') {
    return i + 1;
  }
  return 0;
}

// Appends `str` (up to `end`) to `out`, replacing placeholders with values
// from `values`.
//
// Unknown placeholders are kept as-is, unless `strict` is set, in which case
// FALSE is returned instead.
static gboolean replace_placeholders(GString *out, const char *str,
                                     const char *end, GHashTable *values,
                                     gboolean strict) {
  while (str < end) {
    size_t len = placeholder_length(str);
    if (len > 0 && str + len <= end) {
      char *key = g_strndup(str, len);
      const char *value = g_hash_table_lookup(values, key);
      g_free(key);

      if (value != NULL) {
        g_string_append(out, value);
      } else if (strict) {
        return FALSE;
      } else {
        g_string_append_len(out, str, len);
      }
      str += len;
    } else {
      g_string_append_c(out, *str);
      str++;
    }
  }
  return TRUE;
}

char *helper_string_replace_if_exists(char *string, ...) {
  GHashTable *values = g_hash_table_new(g_str_hash, g_str_equal);

  va_list args;
  va_start(args, string);
  const char *key;
  while ((key = va_arg(args, const char *)) != NULL) {
    const char *value = va_arg(args, const char *);
    if (value != NULL) {
      g_hash_table_insert(values, (gpointer)key, (gpointer)value);
    }
  }
  va_end(args);

  GString *out = g_string_new(NULL);
  const char *str = string;

  while (*str != '\0') {
    const char *close = NULL;
    if (*str == '[') {
      close = strchr(str + 1, ']');
    }

    if (close != NULL) {
      // Optional block: only included if all its placeholders have values.
      GString *block = g_string_new(NULL);
      if (replace_placeholders(block, str + 1, close, values, TRUE)) {
        g_string_append_len(out, block->str, block->len);
      }
      g_string_free(block, TRUE);
      str = close + 1;
    } else {
      const char *next = strchr(str + 1, '[');
      const char *end = next != NULL ? next : str + strlen(str);
      replace_placeholders(out, str, end, values, FALSE);
      str = end;
    }
  }

  g_hash_table_destroy(values);
  return g_string_free(out, FALSE);
}
