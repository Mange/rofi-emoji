#ifndef ACTIONS_H
#define ACTIONS_H

#include <rofi/helper.h>
#include <rofi/mode.h>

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

typedef struct EmojiModePrivateData EmojiModePrivateData;

Action parse_action(const char *name);

ModeMode perform_action(EmojiModePrivateData *pd, const Action action,
                        unsigned int line);

#endif // ACTIONS_H
