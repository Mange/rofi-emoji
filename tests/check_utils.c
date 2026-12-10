#include <check.h>
#include <glib.h>
#include <stdlib.h>

#include "../src/utils.h"

START_TEST(test_capitalize) {
  g_autofree char *str = g_strdup("hello world");
  g_autofree char *upper = g_strdup("HELLO WORLD");

  capitalize(str);
  capitalize(upper);

  ck_assert_str_eq(str, "Hello world");
  ck_assert_str_eq(upper, "HELLO WORLD");
}
END_TEST

START_TEST(test_tokenize_search_simple_query) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "hello  world  ";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "hello world");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_ptr_eq(subgroup_query, NULL);

  // query is a copy of the input
  query[0] = 'b';
  ck_assert_str_eq(query, "bello world");
  ck_assert_str_eq(input, "hello  world  ");
}
END_TEST

START_TEST(test_tokenize_search_empty_query) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_ptr_eq(subgroup_query, NULL);
}
END_TEST

START_TEST(test_tokenize_search_group_query) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "hello @group world";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "hello world");
  ck_assert_str_eq(group_query, "group");
  ck_assert_ptr_eq(subgroup_query, NULL);
}
END_TEST

START_TEST(test_tokenize_search_subgroup_query) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "hello #sub world";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "hello world");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_str_eq(subgroup_query, "sub");
}
END_TEST

START_TEST(test_tokenize_search_complex_query) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "@group unicorn #animal";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "unicorn");
  ck_assert_str_eq(group_query, "group");
  ck_assert_str_eq(subgroup_query, "animal");
}
END_TEST

START_TEST(test_tokenize_search_empty_filters) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "@ #";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_ptr_eq(subgroup_query, NULL);
}
END_TEST

START_TEST(test_tokenize_search_only_group) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "@hello";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "");
  ck_assert_str_eq(group_query, "hello");
  ck_assert_ptr_eq(subgroup_query, NULL);
}
END_TEST

START_TEST(test_tokenize_search_repeated_filters) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "1 @a #x 2 #y @b 3";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "1 2 3");
  ck_assert_str_eq(group_query, "a b");
  ck_assert_str_eq(subgroup_query, "x y");
}
END_TEST

START_TEST(test_tokenize_search_strange_inputs) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "@ @ # #### hello\t#@ world   ";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "hello world");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_str_eq(subgroup_query, "@");

  g_clear_pointer(&query, g_free);
  g_clear_pointer(&group_query, g_free);
  g_clear_pointer(&subgroup_query, g_free);

  input = "@";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_ptr_eq(subgroup_query, NULL);
}
END_TEST

START_TEST(test_codepoint) {
  g_autofree char *cp = NULL;

  cp = codepoint("A");
  ck_assert_str_eq(cp, "U+0041");
  g_clear_pointer(&cp, g_free);

  cp = codepoint("🙃");
  ck_assert_str_eq(cp, "U+1F643");
  g_clear_pointer(&cp, g_free);

  cp = codepoint("🇸🇪");
  ck_assert_str_eq(cp, "U+1F1F8 U+1F1EA");
  g_clear_pointer(&cp, g_free);
}
END_TEST

START_TEST(test_find_data_dirs) {
  // This should include the user's data dir, and the ones set up in `main`
  // below (which is two).
  g_auto(GStrv) dirs = find_data_dirs();
  ck_assert_int_eq(g_strv_length(dirs), 3);

  // The first directory is the user's data dir.
  ck_assert_str_eq(dirs[0], g_get_user_data_dir());
  ck_assert_str_eq(dirs[1], TEST_DATA_DIR "/first");
  ck_assert_str_eq(dirs[2], TEST_DATA_DIR "/second");
}
END_TEST

START_TEST(test_find_data_file_in) {
  const char *const data_dirs[] = {TEST_DATA_DIR "/first",
                                   TEST_DATA_DIR "/second", NULL};

  g_autofree char *path = NULL;
  g_autoptr(GError) error = NULL;

  // Finds the file in the first directory.
  ck_assert_msg(find_data_file_in(data_dirs, "in-first", &path, &error) == TRUE,
                "find_data_file_in returned FALSE: %s", error->message);
  ck_assert_str_eq(path, TEST_DATA_DIR "/first/rofi-emoji/in-first");
  g_clear_pointer(&path, g_free);
  g_clear_pointer(&error, g_error_free);

  // Finds the file in the second directory.
  ck_assert_msg(find_data_file_in(data_dirs, "in-second", &path, &error) ==
                    TRUE,
                "find_data_file_in returned FALSE: %s", error->message);
  ck_assert_str_eq(path, TEST_DATA_DIR "/second/rofi-emoji/in-second");
  g_clear_pointer(&path, g_free);
  g_clear_pointer(&error, g_error_free);

  // Prefers the first directory if the file exists in both.
  ck_assert_msg(find_data_file_in(data_dirs, "in-both", &path, &error) == TRUE,
                "find_data_file_in returned FALSE: %s", error->message);
  ck_assert_str_eq(path, TEST_DATA_DIR "/first/rofi-emoji/in-both");
  g_clear_pointer(&path, g_free);
  g_clear_pointer(&error, g_error_free);

  // Non-existent file lists all the paths searched.
  ck_assert_int_eq(
      find_data_file_in(data_dirs, "does-not-exist", &path, &error), FALSE);
  ck_assert_ptr_null(path);
  ck_assert_ptr_nonnull(error);

  char *expected = TEST_DATA_DIR "/first/rofi-emoji/does-not-exist";
  ck_assert_msg(strstr(error->message, expected),
                "Error message does not contain expected path (\"%s\"): %s",
                expected, error->message);

  expected = TEST_DATA_DIR "/second/rofi-emoji/does-not-exist";
  ck_assert_msg(strstr(error->message, expected),
                "Error message does not contain expected path (\"%s\"): %s",
                expected, error->message);
  g_clear_pointer(&error, g_error_free);
}
END_TEST

START_TEST(test_find_clipboard_adapter) {
  g_autofree char *adapter = NULL;
  g_autoptr(GError) error = NULL;

  //
  // Finds the adapter in the second directory.
  //
  ck_assert_msg(
      find_clipboard_adapter("clipboard-adapter.sh", &adapter, &error) == TRUE,
      "find_clipboard_adapter returned FALSE: %s", error->message);
  ck_assert_ptr_null(error);
  ck_assert_str_eq(adapter,
                   TEST_DATA_DIR "/second/rofi-emoji/clipboard-adapter.sh");
  g_clear_pointer(&adapter, g_free);

  //
  // Sets an error if adapter is not found.
  //
  ck_assert_int_eq(
      find_clipboard_adapter("does-not-exist.sh", &adapter, &error), FALSE);
  ck_assert_ptr_null(adapter);
  ck_assert_ptr_nonnull(error);
  // The first directory path is present in the error message.
  char *expected = TEST_DATA_DIR "/first/rofi-emoji/does-not-exist.sh";
  ck_assert_msg(strstr(error->message, expected),
                "Error message does not contain expected path (\"%s\"): %s",
                expected, error->message);
  g_clear_pointer(&error, g_error_free);
}
END_TEST

START_TEST(test_run_clipboard_adapter) {
  // See adapter source code for the behaviors of each scenario.
  char *adapter = TEST_DATA_DIR "/second/rofi-emoji/clipboard-adapter.sh";
  g_autoptr(GError) error = NULL;

  //
  // Successful adapter call reads the emoji data correctly.
  //
  ck_assert_msg(run_clipboard_adapter(adapter, "verify", "correct", &error) ==
                    TRUE,
                "run_clipboard_adapter returned FALSE: %s", error->message);
  ck_assert_ptr_null(error);
  // Sanity check: Wrong emoji contents fails verification.
  ck_assert_int_eq(run_clipboard_adapter(adapter, "verify", "wrong", &error),
                   FALSE);
  g_clear_pointer(&error, g_error_free);

  //
  // Adapter exiting with non-zero exit code is reported as an error.
  //
  ck_assert_int_eq(run_clipboard_adapter(adapter, "fail1", "data", &error),
                   FALSE);
  ck_assert_ptr_nonnull(error);
  ck_assert_str_eq(error->message, "clipboard-adapter exited with 1");
  g_clear_pointer(&error, g_error_free);

  ck_assert_int_eq(run_clipboard_adapter(adapter, "fail2", "data", &error),
                   FALSE);
  ck_assert_ptr_nonnull(error);
  ck_assert_str_eq(error->message, "clipboard-adapter exited with 2");
  g_clear_pointer(&error, g_error_free);

  //
  // Handles pipes closing early.
  //
  ck_assert_int_eq(run_clipboard_adapter(adapter, "die", "data", &error),
                   FALSE);
  ck_assert_ptr_nonnull(error);
  g_clear_pointer(&error, g_error_free);

  //
  // Failing to execute is an error.
  //
  ck_assert_int_eq(
      run_clipboard_adapter("does-not-exist.sh", "verify", "correct", &error),
      FALSE);
  ck_assert_ptr_nonnull(error);
  g_clear_pointer(&error, g_error_free);
}
END_TEST

static Suite *utils_suite(void) {
  Suite *s;
  TCase *tc_strings;
  TCase *tc_tokenize;
  TCase *tc_codepoint;
  TCase *tc_clipboard;
  TCase *tc_paths;

  s = suite_create("Utils");

  tc_strings = tcase_create("Strings");
  tcase_add_test(tc_strings, test_capitalize);

  tc_tokenize = tcase_create("Tokenize");
  tcase_add_test(tc_tokenize, test_tokenize_search_simple_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_empty_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_group_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_subgroup_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_complex_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_empty_filters);
  tcase_add_test(tc_tokenize, test_tokenize_search_only_group);
  tcase_add_test(tc_tokenize, test_tokenize_search_repeated_filters);
  tcase_add_test(tc_tokenize, test_tokenize_search_strange_inputs);

  tc_codepoint = tcase_create("Codepoint");
  tcase_add_test(tc_codepoint, test_codepoint);

  tc_clipboard = tcase_create("Clipboard");
  tcase_add_test(tc_clipboard, test_find_clipboard_adapter);
  tcase_add_test(tc_clipboard, test_run_clipboard_adapter);

  tc_paths = tcase_create("Paths");
  tcase_add_test(tc_paths, test_find_data_dirs);
  tcase_add_test(tc_paths, test_find_data_file_in);

  suite_add_tcase(s, tc_strings);
  suite_add_tcase(s, tc_tokenize);
  suite_add_tcase(s, tc_codepoint);
  suite_add_tcase(s, tc_clipboard);
  suite_add_tcase(s, tc_paths);

  return s;
}

int main(void) {
  g_setenv("XDG_DATA_DIRS", TEST_DATA_DIR "/first:" TEST_DATA_DIR "/second",
           TRUE);

  guint number_failed;
  Suite *s;
  SRunner *sr;

  s = utils_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_VERBOSE);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
