#ifndef PRIVATE_DATA_H
#define PRIVATE_DATA_H

// Must be included before other rofi includes.
#include <rofi/mode.h>

#include <glib.h>

#include "emoji.h"

typedef enum {
  EMOJI_EVENT_SELECT_DEFAULT,
  EMOJI_EVENT_SELECT_ALTERNATIVE,
  EMOJI_EVENT_SELECT_CUSTOM_1,
  EMOJI_EVENT_EXIT,
} Event;

typedef enum {
  EMOJI_ACTION_NOOP,
  EMOJI_ACTION_INSERT_EMOJI,
  EMOJI_ACTION_INSERT_NO_COPY_EMOJI,
  EMOJI_ACTION_COPY_EMOJI,
  EMOJI_ACTION_OUTPUT_EMOJI,
  EMOJI_ACTION_COPY_NAME,
  EMOJI_ACTION_COPY_CODEPOINT,
  EMOJI_ACTION_OPEN_MENU,
  EMOJI_ACTION_EXIT_MENU,
  EMOJI_ACTION_EXIT_SEARCH,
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
                              emoji_mode_private_data_free)

#endif // PRIVATE_DATA_H
