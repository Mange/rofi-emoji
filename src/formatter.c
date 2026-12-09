#include <glib.h>
#include <rofi/helper.h>
#include <string.h>

#include "emoji.h"
#include "formatter.h"
#include "utils.h"

static char *new_format_entry(const char *text) {
  if (text == NULL) {
    return NULL;
  }

  if (strlen(text) == 0) {
    return NULL;
  }

  char *escaped = g_markup_escape_text(text, -1);

  return escaped;
}

char *format_emoji(const Emoji *emoji, const char *format) {
  g_autofree char *bytes = new_format_entry(emoji->bytes);
  g_autofree char *name = new_format_entry(emoji->name);
  g_autofree char *group = new_format_entry(emoji->group);
  g_autofree char *subgroup = new_format_entry(emoji->subgroup);

  g_autofree char *keywords_str = g_strjoinv(", ", emoji->keywords);
  g_autofree char *keywords_entry = new_format_entry(keywords_str);

  g_autofree char *cp = codepoint(emoji->bytes);

  // clang-format off
  char *formatted = helper_string_replace_if_exists(
    (char *) format, // LOL C. "trust me bro"
    "{emoji}", bytes,
    "{name}", name,
    "{group}", group,
    "{subgroup}", subgroup,
    "{keywords}", keywords_entry,
    "{codepoint}", cp,
    NULL
  );
  // clang-format on

  return formatted;
}
