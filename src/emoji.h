#ifndef EMOJI_H
#define EMOJI_H

#include <glib.h>

typedef struct Emoji {
  char *bytes;
  char *name;
  char *group;
  char *subgroup;

  char **keywords;
} Emoji;

/**
 * Creates a new Emoji struct from **borrowed** data. Input will be cloned and
 * the caller retains ownership of the input data.
 */
Emoji *emoji_new(const char *bytes, const char *name, const char *group,
                 const char *subgroup, const char *const *keywords);

/**
 * Creates a new Emoji struct from **owned** data. Ownership is transferred to
 * the struct.
 */
Emoji *emoji_new_owned(char *bytes, char *name, char *group, char *subgroup,
                       char **keywords);

void emoji_free(Emoji *emoji);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(Emoji, emoji_free);

#endif // EMOJI_H
