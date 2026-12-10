#include <rofi/helper.h>

#include "formatter.h"
#include "menu.h"
#include "private_data.h"
#include "utils.h"

typedef enum {
  EMOJI_MENU_PRIMARY,
  EMOJI_MENU_SECONDARY,
  EMOJI_MENU_INSERT_NO_COPY,
  EMOJI_MENU_NAME,
  EMOJI_MENU_CODEPOINT,
  EMOJI_MENU_BACK,

  NUM_MENU_ITEMS,
} MenuItem;

char *emoji_menu_get_display_value(const EmojiModePrivateData *pd,
                                   unsigned int line) {
  g_assert(line < NUM_MENU_ITEMS);
  MenuItem item = (MenuItem)line;

  g_return_val_if_fail(pd->selected_emoji != NULL, NULL);

  switch (item) {
  case EMOJI_MENU_BACK:
    return g_strdup("⬅ Back to search");
  case EMOJI_MENU_PRIMARY:
    return format_emoji(pd->selected_emoji,
                        pd->search_default_action == EMOJI_ACTION_INSERT_EMOJI
                            ? "Copy emoji ({emoji})"
                            : "Insert emoji ({emoji})");
  case EMOJI_MENU_SECONDARY:
    return format_emoji(pd->selected_emoji,
                        pd->search_default_action == EMOJI_ACTION_INSERT_EMOJI
                            ? "Insert emoji ({emoji})"
                            : "Copy emoji ({emoji})");
  case EMOJI_MENU_INSERT_NO_COPY:
    return format_emoji(pd->selected_emoji,
                        "Insert (without copying) emoji ({emoji})");
  case EMOJI_MENU_NAME:
    return format_emoji(pd->selected_emoji, "Copy name (<tt>{name}</tt>)");
  case EMOJI_MENU_CODEPOINT:
    return format_emoji(pd->selected_emoji,
                        "Copy codepoint (<tt>{codepoint}</tt>)");
  case NUM_MENU_ITEMS:
    break;
  }

  g_assert_not_reached();
  return NULL;
}

void emoji_menu_init(EmojiModePrivateData *pd) {
  emoji_menu_destroy(pd);

  if (pd->selected_emoji != NULL) {
    char **items = g_new0(char *, NUM_MENU_ITEMS + 1);
    for (size_t i = 0; i < NUM_MENU_ITEMS; ++i) {
      items[i] = emoji_menu_get_display_value(pd, i);
    }

    pd->menu_matcher_strings = items;
  }
}

void emoji_menu_destroy(EmojiModePrivateData *pd) {
  g_clear_pointer(&pd->menu_matcher_strings, g_strfreev);
}

unsigned int emoji_menu_get_num_entries(const EmojiModePrivateData *pd) {
  UNUSED(pd);
  return NUM_MENU_ITEMS;
}

char *emoji_menu_get_message(const EmojiModePrivateData *pd) {
  Emoji *emoji = pd->selected_emoji;
  if (emoji == NULL) {
    return NULL;
  }

  return format_emoji(emoji, "{emoji} <span weight='bold'>{name}</span>\n"
                             "{group} [» {subgroup}]\n"
                             "[<span font-size='small'>Keywords: <span "
                             "style='oblique'>{keywords}</span></span>]");
}

char *emoji_menu_preprocess_input(EmojiModePrivateData *pd, const char *input) {
  UNUSED(pd);
  return g_strdup(input);
}

int emoji_menu_token_match(const EmojiModePrivateData *pd,
                           rofi_int_matcher **tokens, unsigned int line) {
  return line < NUM_MENU_ITEMS &&
         helper_token_match(tokens, pd->menu_matcher_strings[line]);
}

static Action emoji_menu_select_item(EmojiModePrivateData *pd,
                                     unsigned int line) {
  if (line >= NUM_MENU_ITEMS) {
    return EMOJI_ACTION_NOOP;
  }

  switch (line) {
  case EMOJI_MENU_BACK:
    return EMOJI_ACTION_EXIT_MENU;
  case EMOJI_MENU_PRIMARY:
    return pd->search_default_action == EMOJI_ACTION_INSERT_EMOJI
               ? EMOJI_ACTION_COPY_EMOJI
               : EMOJI_ACTION_INSERT_EMOJI;
  case EMOJI_MENU_SECONDARY:
    return pd->search_default_action == EMOJI_ACTION_INSERT_EMOJI
               ? EMOJI_ACTION_INSERT_EMOJI
               : EMOJI_ACTION_COPY_EMOJI;
  case EMOJI_MENU_INSERT_NO_COPY:
    return EMOJI_ACTION_INSERT_NO_COPY_EMOJI;
  case EMOJI_MENU_NAME:
    return EMOJI_ACTION_COPY_NAME;
  case EMOJI_MENU_CODEPOINT:
    return EMOJI_ACTION_COPY_CODEPOINT;
  default:
    g_assert_not_reached();
  }
}

Action emoji_menu_on_event(EmojiModePrivateData *pd, const Event event,
                           unsigned int line) {
  switch (event) {
  case EMOJI_EVENT_SELECT_DEFAULT:
    return emoji_menu_select_item(pd, line);
  case EMOJI_EVENT_EXIT:
    return EMOJI_ACTION_EXIT_MENU;
  default:
    return EMOJI_ACTION_NOOP;
  }
}
