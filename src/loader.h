#ifndef LOADER_H
#define LOADER_H

#include <glib.h>

#include "emoji.h"

#define EMOJI_LOADER_ERROR (emoji_loader_error_quark())
GQuark emoji_loader_error_quark(void);

gboolean read_emojis_from_file(const char *path, GPtrArray **emojis,
                               GError **error);
gboolean parse_emoji_from_line(const char *line, Emoji **emoji, GError **error);

const char *scan_until(const char until, const char *input, char **result);

#endif // LOADER_H
