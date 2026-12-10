#include <glib.h>
#include <string.h>

// Must be included before other rofi includes.
#include <rofi/mode.h>

#include <rofi/helper.h>
#include <rofi/mode-private.h>

#include "actions.h"
#include "emoji.h"
#include "formatter.h"
#include "loader.h"
#include "menu.h"
#include "plugin.h"
#include "private_data.h"
#include "search.h"
#include "utils.h"

G_MODULE_EXPORT Mode mode;

static inline gboolean in_menu(const EmojiModePrivateData *pd) {
  return pd->selected_emoji != NULL;
}

/*
 * Try to find the location of the emoji file by looking at command line
 * arguments and then falling back to the default filename in the XDG data
 * directories.
 */
static gboolean find_emoji_file(char **path, GError **error) {
  char *arg = NULL;
  if (find_arg_str("-emoji-file", &arg)) {
    if (!g_file_test(arg, G_FILE_TEST_IS_REGULAR)) {
      g_autofree char *display_name = g_filename_display_name(arg);
      g_set_error(error, EMOJI_FIND_ERROR, 0, "<tt>%s</tt> is not a file.",
                  display_name);
      return FALSE;
    }

    *path = g_strdup(arg);
    g_clear_error(error);
    return TRUE;
  }

  g_auto(GStrv) data_dirs = find_data_dirs();
  return find_data_file_in((const char *const *)data_dirs, "all_emojis.txt",
                           path, error);
}

static void get_emoji(EmojiModePrivateData *pd) {
  g_autofree char *path = NULL;
  g_autoptr(GError) error = NULL;

  if (!find_emoji_file(&path, &error)) {
    g_clear_pointer(&pd->message, g_free);
    pd->message = g_strdup(error->message);
    return;
  }

  g_clear_pointer(&pd->emojis, g_ptr_array_unref);
  if (!read_emojis_from_file(path, &pd->emojis, &error)) {
    g_clear_pointer(&pd->message, g_free);
    pd->message = g_strdup(error->message);
    return;
  }
}

/**
 * Initialize mode
 *
 * @param mode The mode to initialize
 *
 * @returns FALSE if there was a failure, TRUE if successful
 */
static gboolean emoji_mode_init(Mode *sw) {
  if (mode_get_private_data(sw)) {
    return TRUE;
  }

  EmojiModePrivateData *pd = emoji_mode_private_data_new();
  mode_set_private_data(sw, (void *)pd);

  char *format;
  if (find_arg_str("-emoji-format", &format)) {
    // We want ownership of this data and not rely on a reference to global
    // data.
    pd->format = g_strdup(format);
  }

  char *emoji_mode;
  if (find_arg_str("-emoji-mode", &emoji_mode)) {
    pd->search_default_action = parse_action(emoji_mode);
  }

  get_emoji(pd);
  if (pd->emojis == NULL) {
    return FALSE;
  }

  emoji_search_init(pd);
  emoji_menu_init(pd);

  return TRUE;
}

/**
 * Get the number of entries in the mode.
 *
 * @param sw The mode to query
 *
 * @returns an unsigned in with the number of entries.
 */
static unsigned int emoji_mode_get_num_entries(const Mode *sw) {
  const EmojiModePrivateData *pd = mode_get_private_data(sw);

  if (in_menu(pd)) {
    return emoji_menu_get_num_entries(pd);
  } else {
    return emoji_search_get_num_entries(pd);
  }
}

/**
 * Acts on the user interaction.
 *
 * @param sw The mode to query
 * @param menu_retv The menu return value.
 * @param input Pointer to the user input string. [in][out]
 * @param selected_line the line selected by the user.
 *
 * @returns the next #ModeMode.
 */
static ModeMode emoji_mode_result(Mode *sw, int mretv, char **input,
                                  unsigned int selected_line) {
  UNUSED(input);
  EmojiModePrivateData *pd = mode_get_private_data(sw);
  Event event = EMOJI_EVENT_EXIT;

  if (mretv & MENU_NEXT) {
    return NEXT_DIALOG;
  } else if (mretv & MENU_PREVIOUS) {
    return PREVIOUS_DIALOG;
  } else if (mretv & MENU_QUICK_SWITCH) {
    return (mretv & MENU_LOWER_MASK);
  } else if ((mretv & MENU_ENTRY_DELETE) == MENU_ENTRY_DELETE) {
    return RESET_DIALOG;
  } else if (mretv & MENU_CANCEL) {
    event = EMOJI_EVENT_EXIT;
  } else if (mretv & MENU_CUSTOM_COMMAND) {
    if ((mretv & MENU_LOWER_MASK) == 0) {
      event = EMOJI_EVENT_SELECT_CUSTOM_1;
    } else {
      return RELOAD_DIALOG;
    }
  } else if ((mretv & MENU_OK)) {
    if ((mretv & MENU_CUSTOM_ACTION) == MENU_CUSTOM_ACTION) {
      event = EMOJI_EVENT_SELECT_ALTERNATIVE;
    } else {
      event = EMOJI_EVENT_SELECT_DEFAULT;
    }
  }

  Action action = EMOJI_ACTION_EXIT_SEARCH;
  if (in_menu(pd)) {
    action = emoji_menu_on_event(pd, event, selected_line);
  } else {
    action = emoji_search_on_event(pd, event, selected_line);
  }
  return perform_action(pd, action, selected_line);
}

/**
 * Destroy the mode
 *
 * @param sw The mode to destroy
 *
 */
static void emoji_mode_destroy(Mode *sw) {
  EmojiModePrivateData *pd = mode_get_private_data(sw);
  if (pd == NULL) {
    return;
  }
  emoji_mode_private_data_free(pd);
  mode_set_private_data(sw, NULL);
}

/**
 * Query the mode for a user display.
 *
 * @param sw The mode to query
 *
 * @return a new allocated (valid pango markup) message to display (user should
 * free).
 */
static char *emoji_get_message(const Mode *sw) {
  EmojiModePrivateData *pd = mode_get_private_data(sw);

  if (pd->message != NULL) {
    return g_strdup(pd->message);
  }

  if (in_menu(pd)) {
    return emoji_menu_get_message(pd);
  } else {
    return emoji_search_get_message(pd);
  }
}

/**
 * Returns the string as it should be displayed for the entry and the state of
 * how it should be displayed.
 * @param sw The mode to query
 * @param selected_line The entry to query
 * @param state The state of the entry [out]
 * @param attribute_list List of extra (pango) attribute to apply when
 * displaying. [out][null]
 * @param get_entry If the should be returned.
 *
 * @returns allocated new string and state when get_entry is TRUE otherwise just
 * the state.
 */
static char *emoji_get_display_value(const Mode *sw, unsigned int selected_line,
                                     int *state, GList **attr_list,
                                     int get_entry) {
  UNUSED(attr_list);
  EmojiModePrivateData *pd = mode_get_private_data(sw);

  *state |= STATE_MARKUP;

  // Only return the string if requested, otherwise only set state.
  if (!get_entry) {
    return NULL;
  }

  if (in_menu(pd)) {
    return emoji_menu_get_display_value(pd, selected_line);
  } else {
    return emoji_search_get_display_value(pd, selected_line);
  }
}

/**
 * @param sw The mode object.
 * @param tokens The tokens to match against.
 * @param index  The index in this plugin to match against.
 *
 * Match the entry.
 *
 * @param returns try when a match.
 */
static int emoji_token_match(const Mode *sw, rofi_int_matcher **tokens,
                             unsigned int index) {
  EmojiModePrivateData *pd = mode_get_private_data(sw);

  if (in_menu(pd)) {
    return emoji_menu_token_match(pd, tokens, index);
  } else {
    return emoji_search_token_match(pd, tokens, index);
  }
}

static char *emoji_preprocess_input(Mode *sw, const char *input) {
  EmojiModePrivateData *pd = mode_get_private_data(sw);
  if (in_menu(pd)) {
    return emoji_menu_preprocess_input(pd, input);
  } else {
    return emoji_search_preprocess_input(pd, input);
  }
}

Mode mode = {
    .abi_version = ABI_VERSION,
    .name = "emoji",
    .cfg_name_key = "emoji",
    .type = MODE_TYPE_SWITCHER,
    ._init = emoji_mode_init,
    ._get_num_entries = emoji_mode_get_num_entries,
    ._result = emoji_mode_result,
    ._destroy = emoji_mode_destroy,
    ._token_match = emoji_token_match,
    ._get_display_value = emoji_get_display_value,
    ._get_message = emoji_get_message,
    ._get_completion = NULL,
    ._preprocess_input = emoji_preprocess_input,
    ._completer_result = NULL,
    .private_data = NULL,
    .free = NULL,
};
