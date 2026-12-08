#ifndef PRIVATE_DATA_H
#define PRIVATE_DATA_H

// Must be included before other rofi includes.
#include <rofi/mode.h>

#include <glib.h>

#include "emoji.h"

typedef enum {
  SELECT_DEFAULT,
  SELECT_ALTERNATIVE,
  SELECT_CUSTOM_1,
  EXIT,
} Event;

typedef enum {
  NOOP,
  INSERT_EMOJI,
  INSERT_NO_COPY_EMOJI,
  COPY_EMOJI,
  OUTPUT_EMOJI,
  COPY_NAME,
  COPY_CODEPOINT,
  OPEN_MENU,
  EXIT_MENU,
  EXIT_SEARCH,
} Action;

typedef struct {
  GPtrArray *emojis;
  Emoji *selected_emoji;
  char *message;

  // For search
  Action search_default_action;
  char **search_matcher_strings;
  char *format;
  rofi_int_matcher **group_matchers;
  rofi_int_matcher **subgroup_matchers;

  // For menu
  char **menu_matcher_strings;
} EmojiModePrivateData;

EmojiModePrivateData *emoji_mode_private_data_new(void);
void emoji_mode_private_data_free(EmojiModePrivateData *pd);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(EmojiModePrivateData,
                              emoji_mode_private_data_free);

#endif // PRIVATE_DATA_H
