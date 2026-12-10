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

/**
 * Show a GError message to the user by setting the `pd->message` field, which
 * will be rendered by Rofi.
 *
 * If passed `NULL`, the message is cleared.
 *
 * `error` is owned by the caller. Data is duplicated.
 */
static void update_user_error(EmojiModePrivateData *pd, const GError *error) {
  g_clear_pointer(&pd->message, g_free);
  if (error) {
    pd->message = g_strdup(error->message);
  }
}

/**
 * Helper wrapper for standard actions, where a successful action should
 * MODE_EXIT and a failure should be shown using RELOAD_DIALOG.
 *
 * `error` is owned by the caller. Data is duplicated.
 */
static ModeMode handle_action_result(EmojiModePrivateData *pd, gboolean result,
                                     const GError *error) {
  update_user_error(pd, error);

  if (result && error == NULL) {
    return MODE_EXIT;
  } else {
    return RELOAD_DIALOG; // Show message to user.
  }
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

static gboolean text_adapter_action(const char *action, const char *text,
                                    GError **error) {
  g_autofree char *adapter = NULL;

  if (!find_clipboard_adapter("clipboard-adapter.sh", &adapter, error)) {
    g_prefix_error(error, "Failed to find clipboard adapter: ");
    return FALSE;
  }

  if (!run_clipboard_adapter(adapter, action, text, error)) {
    g_prefix_error(error, "Failed to run clipboard adapter: ");
    return FALSE; // Show message to user.
  }

  return TRUE;
}

static ModeMode copy_emoji(EmojiModePrivateData *pd, unsigned int line) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  g_autoptr(GError) error = NULL;
  return handle_action_result(
      pd, text_adapter_action("copy", emoji->bytes, &error), error);
}

static ModeMode insert_emoji(EmojiModePrivateData *pd, unsigned int line,
                             bool copy) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  // Must hide window and give back focus to whatever app should receive the
  // insert action.
  rofi_view_hide();

  g_autoptr(GError) error = NULL;
  const char *action = copy ? "insert" : "insert_no_copy";
  text_adapter_action(action, emoji->bytes, &error);

  // Since Rofi window is hidden, an error message cannot be displayed normally.
  // Log it instead.
  if (error) {
    g_warning("%s\n", error->message);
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

  g_autoptr(GError) error = NULL;
  g_autofree char *cp = codepoint(emoji->bytes);
  return handle_action_result(pd, text_adapter_action("copy", cp, &error),
                              error);
}

static ModeMode copy_name(EmojiModePrivateData *pd, unsigned int line) {
  const Emoji *emoji = get_selected_emoji(pd, line);
  if (emoji == NULL) {
    return MODE_EXIT;
  }

  g_autoptr(GError) error = NULL;
  return handle_action_result(
      pd, text_adapter_action("copy", emoji->name, &error), error);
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
