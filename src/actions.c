#include <glib.h>
#include <stdbool.h>
#include <string.h>

#include "actions.h"
#include "menu.h"
#include "private_data.h"
#include "utils.h"

// Not exported by Rofi
void rofi_view_hide(void);

static const struct {
  const char *name;
  Action action;
} action_map[] = {
    {"copy", EMOJI_ACTION_COPY_EMOJI},
    {"insert", EMOJI_ACTION_INSERT_EMOJI},
    {"insert_no_copy", EMOJI_ACTION_INSERT_NO_COPY_EMOJI},
    {"menu", EMOJI_ACTION_OPEN_MENU},
    {"stdout", EMOJI_ACTION_OUTPUT_EMOJI},
};

Action parse_action(const char *name) {
  for (size_t i = 0; i < G_N_ELEMENTS(action_map); ++i) {
    if (strcmp(name, action_map[i].name) == 0) {
      return action_map[i].action;
    }
  }
  g_warning("Invalid emoji-mode: %s. Falling back to insert.\n", name);
  return EMOJI_ACTION_INSERT_EMOJI;
}

static Emoji *get_selected_emoji(EmojiModePrivateData *pd, unsigned int line) {
  if (pd->selected_emoji != NULL) {
    return pd->selected_emoji;
  }

  if (line >= pd->emojis->len) {
    return NULL;
  }

  return g_ptr_array_index(pd->emojis, line);
}

static ModeMode text_adapter_action(const char *action,
                                    EmojiModePrivateData *pd,
                                    const char *text) {
  g_autofree char *adapter = NULL;
  g_autoptr(GError) error = NULL;

  // Clear old message first to allow new actions to set it.
  g_clear_pointer(&pd->message, g_free);

  if (!find_clipboard_adapter("clipboard-adapter.sh", &adapter, &error)) {
    g_prefix_error(&error, "Failed to find clipboard adapter: ");
    pd->message = g_strdup(error->message);
    return RELOAD_DIALOG;
  }

  if (!run_clipboard_adapter(adapter, action, text, &error)) {
    g_prefix_error(&error, "Failed to run clipboard adapter: ");
    pd->message = g_strdup(error->message);
    return RELOAD_DIALOG; // Show message to user.
  }

  return MODE_EXIT;
}

static ModeMode copy_emoji(EmojiModePrivateData *pd, unsigned int line) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  return text_adapter_action("copy", pd, emoji->bytes);
}

static ModeMode insert_emoji(EmojiModePrivateData *pd, unsigned int line,
                             bool copy) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  g_clear_pointer(&pd->message, g_free);

  // Must hide window and give back focus to whatever app should receive the
  // insert action.
  rofi_view_hide();

  const char *action = copy ? "insert" : "insert_no_copy";
  text_adapter_action(action, pd, emoji->bytes);

  // If text_adapter_action failed, the message is set but the view is already
  // hidden. Print to stderr in that case.
  if (pd->message != NULL) {
    g_warning("%s\n", pd->message);
  }

  // View is hidden and we cannot get it back again. We must exit at this point.
  return MODE_EXIT;
}

static ModeMode output_emoji(EmojiModePrivateData *pd, unsigned int line) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  // Reuse Rofi's dmenu format settings and semantics.
  char *custom_format = NULL;
  find_arg_str("-format", &custom_format);

  const char *format = (custom_format != NULL) ? custom_format : "s";
  rofi_output_formatted_line(format, emoji->bytes, line, "");

  return MODE_EXIT;
}

static ModeMode copy_codepoint(EmojiModePrivateData *pd, unsigned int line) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  g_autofree char *cp = codepoint(emoji->bytes);
  ModeMode result = text_adapter_action("copy", pd, cp);

  return result;
}

static ModeMode copy_name(EmojiModePrivateData *pd, unsigned int line) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  return text_adapter_action("copy", pd, emoji->name);
}

static ModeMode open_menu(EmojiModePrivateData *pd, unsigned int line) {
  if (line >= pd->emojis->len) {
    return MODE_EXIT;
  }

  Emoji *emoji = g_ptr_array_index(pd->emojis, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  pd->selected_emoji = emoji;
  emoji_menu_init(pd);

  return RESET_DIALOG;
}

static ModeMode exit_menu(EmojiModePrivateData *pd) {
  emoji_menu_destroy(pd);
  pd->selected_emoji = NULL; // Data owned by pd->emojis. No need to clean up.
  return RESET_DIALOG;
}

ModeMode perform_action(EmojiModePrivateData *pd, const Action action,
                        unsigned int line) {
  switch (action) {
  case EMOJI_ACTION_NOOP:
    return RELOAD_DIALOG;
  case EMOJI_ACTION_INSERT_EMOJI:
    return insert_emoji(pd, line, true);
  case EMOJI_ACTION_INSERT_NO_COPY_EMOJI:
    return insert_emoji(pd, line, false);
  case EMOJI_ACTION_COPY_EMOJI:
    return copy_emoji(pd, line);
  case EMOJI_ACTION_OUTPUT_EMOJI:
    return output_emoji(pd, line);
  case EMOJI_ACTION_COPY_NAME:
    return copy_name(pd, line);
  case EMOJI_ACTION_COPY_CODEPOINT:
    return copy_codepoint(pd, line);
  case EMOJI_ACTION_OPEN_MENU:
    return open_menu(pd, line);
  case EMOJI_ACTION_EXIT_MENU:
    return exit_menu(pd);
  case EMOJI_ACTION_EXIT_SEARCH:
    return MODE_EXIT;
  default:
    g_assert_not_reached();
  }
}
