#include <glib.h>

#include "emoji.h"

Emoji *emoji_new(const char *bytes, const char *name, const char *group,
                 const char *subgroup, const char *const *keywords) {
  Emoji *emoji = g_new0(Emoji, 1);
  emoji->bytes = g_strdup(bytes);
  emoji->name = g_strdup(name);
  emoji->group = g_strdup(group);
  emoji->subgroup = g_strdup(subgroup);
  // g_strdupv() should not need to modify input pointers; I assume the
  // declaration just didn't specify `const` for some reason.
  emoji->keywords = g_strdupv((char **)keywords);
  return emoji;
}

Emoji *emoji_new_owned(char *bytes, char *name, char *group, char *subgroup,
                       char **keywords) {
  Emoji *emoji = g_new0(Emoji, 1);
  emoji->bytes = bytes;
  emoji->name = name;
  emoji->group = group;
  emoji->subgroup = subgroup;
  emoji->keywords = keywords;
  return emoji;
}

void emoji_free(Emoji *emoji) {
  if (emoji == NULL) {
    return;
  }
  g_free(emoji->bytes);
  g_free(emoji->name);
  g_free(emoji->group);
  g_free(emoji->subgroup);
  g_strfreev(emoji->keywords);
  g_free(emoji);
}
