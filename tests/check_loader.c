#include <check.h>
#include <glib.h>
#include <stdlib.h>

#include "../src/loader.h"

START_TEST(test_scan_until) {
  const char *input = "this is an example";

  const char *cursor = input;
  g_autofree char *result = NULL;
  cursor = scan_until(' ', cursor, &result);

  ck_assert_str_eq(result, "this");
  ck_assert_str_eq(cursor, "is an example");

  // Result is a copy!
  result[0] = 'X';
  ck_assert_str_eq(result, "Xhis");
  ck_assert_str_eq(input, "this is an example");
  g_clear_pointer(&result, g_free);

  // Keep scanning!
  cursor = scan_until('x', cursor, &result);
  ck_assert_str_eq(result, "is an e");
  ck_assert_str_eq(cursor, "ample");
  g_clear_pointer(&result, g_free);

  // Sets NULL result on no match without advancing cursor.
  cursor = scan_until('Z', cursor, &result);
  ck_assert_ptr_eq(result, NULL);
  ck_assert_str_eq(cursor, "ample");
  g_clear_pointer(&result, g_free);
}
END_TEST

START_TEST(test_emoji_parse_line) {
  const char *line = "😀	 Smileys & Emotion 	face-smiling     "
                     "	grinning face 	face    | grin   \n";

  g_autoptr(Emoji) emoji = NULL;
  g_autoptr(GError) error = NULL;
  ck_assert_msg(parse_emoji_from_line(line, &emoji, &error),
                "parse_emoji_from_line error: %s", error->message);
  ck_assert_ptr_null(error);

  ck_assert_str_eq(emoji->bytes, "😀");
  ck_assert_str_eq(emoji->group, "Smileys & Emotion");
  ck_assert_str_eq(emoji->subgroup, "Face-smiling");
  ck_assert_str_eq(emoji->name, "Grinning face");
  ck_assert_int_eq(g_strv_length(emoji->keywords), 2);
  ck_assert_str_eq(emoji->keywords[0], "Face");
  ck_assert_str_eq(emoji->keywords[1], "Grin");
  ck_assert_ptr_eq(emoji->keywords[2], NULL);
}
END_TEST

START_TEST(test_emoji_parse_line_no_newline) {
  const char *line = "😀	 Smileys & Emotion 	face-smiling     "
                     "	grinning face 	face    | grin";

  g_autoptr(Emoji) emoji = NULL;
  g_autoptr(GError) error = NULL;
  ck_assert_msg(parse_emoji_from_line(line, &emoji, &error),
                "parse_emoji_from_line error: %s", error->message);
  ck_assert_ptr_null(error);

  ck_assert_str_eq(emoji->bytes, "😀");
  ck_assert_str_eq(emoji->group, "Smileys & Emotion");
  ck_assert_str_eq(emoji->subgroup, "Face-smiling");
  ck_assert_str_eq(emoji->name, "Grinning face");
  ck_assert_int_eq(g_strv_length(emoji->keywords), 2);
  ck_assert_str_eq(emoji->keywords[0], "Face");
  ck_assert_str_eq(emoji->keywords[1], "Grin");
  ck_assert_ptr_eq(emoji->keywords[2], NULL);
}
END_TEST

START_TEST(test_emoji_parse_skip_redundant_keywords) {
  const char *line =
      "😀	X	X	grinning face 	face|grinning face  |grin  \n";

  g_autoptr(Emoji) emoji = NULL;
  g_autoptr(GError) error = NULL;
  ck_assert_msg(parse_emoji_from_line(line, &emoji, &error),
                "parse_emoji_from_line error: %s", error->message);
  ck_assert_ptr_null(error);

  // The "grinning face" keyword is removed since its the same
  // as the name.
  ck_assert_int_eq(g_strv_length(emoji->keywords), 2);
  ck_assert_str_eq(emoji->keywords[0], "Face");
  ck_assert_str_eq(emoji->keywords[1], "Grin");
  ck_assert_ptr_eq(emoji->keywords[2], NULL);
}
END_TEST

START_TEST(test_emoji_parse_line_no_keywords) {
  const char *line = "😀	 Smileys & Emotion 	face-smiling     "
                     "	grinning face 	";

  g_autoptr(Emoji) emoji = NULL;
  g_autoptr(GError) error = NULL;
  ck_assert_msg(parse_emoji_from_line(line, &emoji, &error),
                "parse_emoji_from_line error: %s", error->message);
  ck_assert_ptr_null(error);

  ck_assert_str_eq(emoji->bytes, "😀");
  ck_assert_str_eq(emoji->group, "Smileys & Emotion");
  ck_assert_str_eq(emoji->subgroup, "Face-smiling");
  ck_assert_str_eq(emoji->name, "Grinning face");
  ck_assert_int_eq(g_strv_length(emoji->keywords), 0);
  ck_assert_ptr_eq(emoji->keywords[0], NULL);
}
END_TEST

START_TEST(test_emoji_parse_bad_input) {
  g_autoptr(Emoji) emoji = NULL;
  g_autoptr(GError) error = NULL;

  ck_assert_int_eq(parse_emoji_from_line("A\tB\tC\tD", &emoji, &error), FALSE);
  ck_assert_ptr_nonnull(error);
  g_clear_pointer(&error, g_error_free);
  g_clear_pointer(&emoji, emoji_free);

  ck_assert_int_eq(parse_emoji_from_line("unexpected input", &emoji, &error),
                   FALSE);
  ck_assert_ptr_nonnull(error);
  g_clear_pointer(&error, g_error_free);
  g_clear_pointer(&emoji, emoji_free);
}
END_TEST

START_TEST(test_load_from_file) {
  const char *path = TEST_DATA_DIR "/second/rofi-emoji/one_emoji.txt";

  g_autoptr(GPtrArray) list = NULL;
  g_autoptr(GError) error = NULL;
  ck_assert_msg(read_emojis_from_file(path, &list, &error),
                "read_emojis_from_file returned FALSE: %s", error->message);

  ck_assert_ptr_null(error);
  ck_assert_ptr_nonnull(list);
  ck_assert_int_eq(list->len, 1);

  Emoji *emoji = g_ptr_array_index(list, 0);
  ck_assert_str_eq(emoji->name, "Face with tears of joy");
}
END_TEST

static Suite *loader_suite(void) {
  Suite *s;
  TCase *tc_scan;
  TCase *tc_parse;
  TCase *tc_load;

  s = suite_create("Loader");
  tc_scan = tcase_create("Scan");
  tcase_add_test(tc_scan, test_scan_until);

  tc_parse = tcase_create("Parse");
  tcase_add_test(tc_scan, test_emoji_parse_line);
  tcase_add_test(tc_scan, test_emoji_parse_line_no_newline);
  tcase_add_test(tc_scan, test_emoji_parse_skip_redundant_keywords);
  tcase_add_test(tc_scan, test_emoji_parse_line_no_keywords);
  tcase_add_test(tc_scan, test_emoji_parse_bad_input);

  tc_load = tcase_create("Load");
  tcase_add_test(tc_load, test_load_from_file);

  suite_add_tcase(s, tc_scan);
  suite_add_tcase(s, tc_parse);
  suite_add_tcase(s, tc_load);

  return s;
}

int main(void) {
  size_t number_failed;
  Suite *s;
  SRunner *sr;

  s = loader_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_VERBOSE);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
