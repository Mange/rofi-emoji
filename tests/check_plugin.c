#include <check.h>
#include <glib.h>
#include <gmodule.h>
#include <rofi/mode-private.h>
#include <stdlib.h>

#include "../src/private_data.h"
#include "rofi_stubs.h"

static Mode *get_mode(void) {
  GModule *self;
  gpointer ptr = NULL;
  Mode *mode;

  ck_assert_msg(g_module_supported(),
                "GModule is not supported on this platform");
  self = g_module_open(NULL, G_MODULE_BIND_LAZY);
  ck_assert_ptr_nonnull(self);

  ck_assert_msg(g_module_symbol(self, "mode", &ptr),
                "Failed to find symbol 'mode' in the plugin");
  ck_assert_ptr_nonnull(ptr);

  mode = (Mode *)ptr;
  g_module_close(self);
  return mode;
}

#define SETUP_PLUGIN()                                                         \
  Mode *mode = get_mode();                                                     \
  ck_assert_ptr_nonnull(mode);                                                 \
  mode->_init(mode);                                                           \
  EmojiModePrivateData *pd =                                                   \
      (EmojiModePrivateData *)mode_get_private_data(mode);                     \
  ck_assert_ptr_nonnull(pd);

#define TEARDOWN_PLUGIN() mode->_destroy(mode);

START_TEST(test_mode_init) {
  SETUP_PLUGIN();

  // There should be no error message if things loaded correctly.
  ck_assert_msg(pd->message == NULL, "Expected no message, got \"%s\"",
                pd->message);

  // Default state.
  ck_assert_msg(pd->selected_emoji == NULL, "No emoji should be selected");
  ck_assert_msg(pd->search_default_action == EMOJI_ACTION_INSERT_EMOJI,
                "Default action should be INSERT_EMOJI");
  ck_assert_msg(pd->format == NULL, "Default format should be NULL");
  ck_assert_msg(pd->group_matchers == NULL,
                "Default group matchers should be NULL");
  ck_assert_msg(pd->subgroup_matchers == NULL,
                "Default subgroup matchers should be NULL");

  // Emojis should have loaded correctly.
  ck_assert_ptr_nonnull(pd->emojis);
  // Test fixture `all_emojis.txt` has 3 emojis.
  ck_assert_int_eq(pd->emojis->len, 3);

  // Search index should be built.
  ck_assert_ptr_nonnull(pd->search_matcher_strings);
  // …but menu should be empty since nothing is selected yet.
  ck_assert_ptr_null(pd->menu_matcher_strings);

  TEARDOWN_PLUGIN();
}
END_TEST

START_TEST(test_mode_init_custom_format) {
  _set_rofi_args(
      (char *[]){"rofi", "-emoji-format", "{emoji} {name} {keywords}", NULL});

  SETUP_PLUGIN();

  ck_assert_str_eq(pd->format, "{emoji} {name} {keywords}");

  TEARDOWN_PLUGIN();
}
END_TEST

START_TEST(test_mode_init_custom_default_action) {
  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", "insert", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action, EMOJI_ACTION_INSERT_EMOJI);
    TEARDOWN_PLUGIN();
  }

  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", "copy", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action, EMOJI_ACTION_COPY_EMOJI);
    TEARDOWN_PLUGIN();
  }

  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", "insert_no_copy", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action,
                     EMOJI_ACTION_INSERT_NO_COPY_EMOJI);
    TEARDOWN_PLUGIN();
  }

  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", "menu", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action, EMOJI_ACTION_OPEN_MENU);
    TEARDOWN_PLUGIN();
  }

  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", "stdout", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action, EMOJI_ACTION_OUTPUT_EMOJI);
    TEARDOWN_PLUGIN();
  }

  // Invalid inputs fall back to INSERT_EMOJI
  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action, EMOJI_ACTION_INSERT_EMOJI);
    TEARDOWN_PLUGIN();
  }

  // Invalid inputs fall back to INSERT_EMOJI
  {
    _set_rofi_args((char *[]){"rofi", "-emoji-mode", "hugs and kisses", NULL});
    SETUP_PLUGIN();
    ck_assert_int_eq(pd->search_default_action, EMOJI_ACTION_INSERT_EMOJI);
    TEARDOWN_PLUGIN();
  }
}
END_TEST

START_TEST(test_mode_init_custom_emoji_path) {
  char *path = TEST_DATA_DIR "/second/rofi-emoji/one_emoji.txt";
  _set_rofi_args((char *[]){"rofi", "-emoji-file", path, NULL});

  SETUP_PLUGIN();

  ck_assert_ptr_nonnull(pd->emojis);
  ck_assert_int_eq(pd->emojis->len, 1);

  TEARDOWN_PLUGIN();
}
END_TEST

static Suite *plugin_suite(void) {
  Suite *s;
  TCase *tc_init;

  s = suite_create("Plugin");
  tc_init = tcase_create("Init");

  tcase_add_test(tc_init, test_mode_init);
  tcase_add_test(tc_init, test_mode_init_custom_format);
  tcase_add_test(tc_init, test_mode_init_custom_default_action);
  tcase_add_test(tc_init, test_mode_init_custom_emoji_path);
  suite_add_tcase(s, tc_init);

  return s;
}

int main(void) {
  g_setenv("XDG_DATA_DIRS", TEST_DATA_DIR "/first:" TEST_DATA_DIR "/second",
           TRUE);

  size_t number_failed;
  Suite *s;
  SRunner *sr;

  s = plugin_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_VERBOSE);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
