#include "private_data.h"
#include "menu.h"
#include "search.h"

EmojiModePrivateData *emoji_mode_private_data_new(void) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  pd->search_default_action = EMOJI_ACTION_INSERT_EMOJI;
  return pd;
}

void emoji_mode_private_data_free(EmojiModePrivateData *pd) {
  emoji_search_destroy(pd);
  emoji_menu_destroy(pd);

  pd->selected_emoji = NULL; // Freed via the emojis list
  g_clear_pointer(&pd->emojis, g_ptr_array_unref);
  g_clear_pointer(&pd->message, g_free);
  g_clear_pointer(&pd->format, g_free);
  g_free(pd);
}
