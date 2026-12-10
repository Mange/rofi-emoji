#ifndef UTILS_H
#define UTILS_H

#include "emoji.h"
#include <glib.h>

// Rofi is not yet exporting these constants in their headers
// https://github.com/DaveDavenport/rofi/blob/79adae77d72be3de96d1c4e6d53b6bae4cb7e00e/include/widgets/textbox.h#L104
#define STATE_MARKUP 8

#define UNUSED(x) (void)(x)

#define EMOJI_FIND_ERROR (emoji_find_error_quark())
GQuark emoji_find_error_quark(void);

#define EMOJI_RUN_ERROR (emoji_run_error_quark())
GQuark emoji_run_error_quark(void);

/**
 * Returns a GStrv of directories to search for data files.
 *
 * This is a combination of the user's data dir and the system data dirs.
 *
 * Returns: (transfer full): A NULL-terminated array of directories. Free with
 * g_strfreev().
 */
GStrv find_data_dirs(void);

gboolean find_data_file_in(const char *const *data_dirs, const char *basename,
                           char **path, GError **error);

gboolean find_clipboard_adapter(const char *name, char **adapter,
                                GError **error);
gboolean run_clipboard_adapter(const char *adapter, const char *action,
                               const char *text, GError **error);
/**
 * Makes the first ASCII character in the string uppercase by modifying it
 * in-place.
 *
 * Does nothing on NULL values or empty strings.
 *
 * Returns the input pointer to allow chaining.
 *
 * Caller retains ownership of `text`.
 */
char *capitalize(char *text);

void tokenize_search(const char *input, char **query, char **group_query,
                     char **subgroup_query);

char *codepoint(const char *bytes);

#endif // UTILS_H
