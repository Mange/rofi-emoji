#ifndef UTILS_H
#define UTILS_H

#include "emoji.h"
#include <glib.h>

// Rofi is not yet exporting these constants in their headers
// https://github.com/DaveDavenport/rofi/blob/79adae77d72be3de96d1c4e6d53b6bae4cb7e00e/include/widgets/textbox.h#L104
#define STATE_MARKUP 8

#define UNUSED(x) (void)(x)

typedef enum {
  SUCCESS = 1,
  NOT_A_FILE = 0,
  CANNOT_DETERMINE_PATH = -1
} FindDataFileResult;
#define EMOJI_FIND_ERROR (emoji_find_error_quark())
GQuark emoji_find_error_quark(void);

typedef enum {
  RUN_IO_ERROR = 1,
  RUN_EXIT_ERROR = 2,
} RunClipboardAdapterError;
#define EMOJI_RUN_ERROR (emoji_run_error_quark())
GQuark emoji_run_error_quark(void);

FindDataFileResult find_data_file_in(const char *const *data_dirs,
                                     const char *basename, char **path);
FindDataFileResult find_data_file(const char *basename, char **path);

gboolean find_clipboard_adapter(const char *name, char **adapter,
                                GError **error);
gboolean run_clipboard_adapter(const char *adapter, const char *action,
                               const char *text, GError **error);
void capitalize(char *text);

void tokenize_search(const char *input, char **query, char **group_query,
                     char **subgroup_query);

char *codepoint(const char *bytes);

#endif // UTILS_H
