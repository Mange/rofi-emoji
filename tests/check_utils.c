#include <check.h>
#include <glib.h>
#include <stdlib.h>

#include "../src/utils.h"

// Private functions under test.
void append(char **dest, const char *addition);
void appendn(char **dest, const char *addition, int n);
void replace(char **dest, const char *replacement);
void replacen(char **dest, const char *replacement, int n);

START_TEST(test_capitalize) {
  g_autofree char *str = g_strdup("hello world");
  g_autofree char *upper = g_strdup("HELLO WORLD");

  capitalize(str);
  capitalize(upper);

  ck_assert_str_eq(str, "Hello world");
  ck_assert_str_eq(upper, "HELLO WORLD");
}
END_TEST

START_TEST(test_append) {
  g_autofree char *dest1 = g_strdup("hello world");
  g_autofree char *dest2 = NULL;

  append(&dest1, "!");
  append(&dest2, "?");

  ck_assert_str_eq(dest1, "hello world!");
  ck_assert_ptr_nonnull(dest2);
  ck_assert_str_eq(dest2, "?");
}
END_TEST

START_TEST(test_appendn) {
  g_autofree char *dest1 = g_strdup("hello world");
  g_autofree char *dest2 = NULL;

  appendn(&dest1, "! How are you?", 2);
  appendn(&dest2, "? Are you there?", 1);

  ck_assert_str_eq(dest1, "hello world! ");
  ck_assert_ptr_nonnull(dest2);
  ck_assert_str_eq(dest2, "?");

  // Does not overflow.
  appendn(&dest1, ":)", 99);
  ck_assert_str_eq(dest1, "hello world! :)");
}
END_TEST

START_TEST(test_replace) {
  g_autofree char *dest1 = g_strdup("hello world");
  g_autofree char *dest2 = NULL;

  replace(&dest1, "goodbye");
  replace(&dest2, "hi");

  ck_assert_str_eq(dest1, "goodbye");
  ck_assert_ptr_nonnull(dest2);
  ck_assert_str_eq(dest2, "hi");

  // Replacements are copies!
  g_autofree char *tmp = g_strdup("new");
  replace(&dest2, tmp);
  tmp[0] = 'X';
  ck_assert_str_eq(dest2, "new");

  // Replacing with NULL frees the string.
  replace(&dest1, NULL);
  ck_assert_ptr_null(dest1);
}

START_TEST(test_replacen) {
  g_autofree char *dest1 = g_strdup("hello world");
  g_autofree char *dest2 = NULL;

  replacen(&dest1, "goodbye", 4);
  replacen(&dest2, "hi", 1);

  ck_assert_str_eq(dest1, "good");
  ck_assert_ptr_nonnull(dest2);
  ck_assert_str_eq(dest2, "h");

  // Replacements are copies!
  g_autofree char *tmp = g_strdup("new");
  replacen(&dest2, tmp, 2);
  tmp[0] = 'X';
  ck_assert_str_eq(dest2, "ne");

  // Replacing with NULL frees the string.
  replacen(&dest1, NULL, 0);
  ck_assert_ptr_null(dest1);
}

START_TEST(test_tokenize_search_simple_query) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "hello  world  ";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "hello  world");
  ck_assert_ptr_eq(group_query, NULL);
  ck_assert_ptr_eq(subgroup_query, NULL);

  // query is a copy of the input
  query[0] = 'b';
  ck_assert_str_eq(query, "bello  world");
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

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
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

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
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

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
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

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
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

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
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

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
}
END_TEST

START_TEST(test_tokenize_search_repeated_filters) {
  g_autofree char *query = NULL;
  g_autofree char *group_query = NULL;
  g_autofree char *subgroup_query = NULL;

  char *input = "1 @a #x 2 #y @b 3";
  tokenize_search(input, &query, &group_query, &subgroup_query);

  ck_assert_str_eq(query, "1 2 3");
  ck_assert_str_eq(group_query, "b");
  ck_assert_str_eq(subgroup_query, "y");

  // query is a copy of the input
  ck_assert_ptr_ne(query, input);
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

START_TEST(test_find_data_file_in) {
  const char *const data_dirs[] = {TEST_DATA_DIR "/first",
                                   TEST_DATA_DIR "/second", NULL};

  g_autofree char *path = NULL;
  FindDataFileResult result;

  // Finds the file in the first directory.
  result = find_data_file_in(data_dirs, "in-first", &path);
  ck_assert_int_eq(result, SUCCESS);
  ck_assert_str_eq(path, TEST_DATA_DIR "/first/rofi-emoji/in-first");
  g_clear_pointer(&path, g_free);

  // Finds the file in the second directory.
  result = find_data_file_in(data_dirs, "in-second", &path);
  ck_assert_int_eq(result, SUCCESS);
  ck_assert_str_eq(path, TEST_DATA_DIR "/second/rofi-emoji/in-second");
  g_clear_pointer(&path, g_free);

  // Prefers the first directory if the file exists in both.
  result = find_data_file_in(data_dirs, "in-both", &path);
  ck_assert_int_eq(result, SUCCESS);
  ck_assert_str_eq(path, TEST_DATA_DIR "/first/rofi-emoji/in-both");
  g_clear_pointer(&path, g_free);

  // Passing empty list returns CANNOT_DETERMINE_PATH.
  result = find_data_file_in(NULL, "in-first", &path);
  ck_assert_int_eq(result, CANNOT_DETERMINE_PATH);
  ck_assert_ptr_null(path);

  // Non-existent file returns NOT_A_FILE, but still sets path to the expected
  // path.
  result = find_data_file_in(data_dirs, "does-not-exist", &path);
  ck_assert_int_eq(result, NOT_A_FILE);
  ck_assert_str_eq(path, TEST_DATA_DIR "/first/rofi-emoji/does-not-exist");
  g_clear_pointer(&path, g_free);
}
END_TEST

START_TEST(test_find_clipboard_adapter) {
  int result;
  g_autofree char *adapter = NULL;
  g_autoptr(GError) error = NULL;

  //
  // Finds the adapter in the second directory.
  //
  result = find_clipboard_adapter("clipboard-adapter.sh", &adapter, &error);
  ck_assert_msg(result == TRUE, "find_clipboard_adapter returned FALSE: %s",
                error->message);
  ck_assert_str_eq(adapter,
                   TEST_DATA_DIR "/second/rofi-emoji/clipboard-adapter.sh");
  ck_assert_ptr_null(error);
  g_clear_pointer(&adapter, g_free);

  //
  // Sets an error if adapter is not found.
  //
  result = find_clipboard_adapter("does-not-exist.sh", &adapter, &error);
  ck_assert_int_eq(result, FALSE);
  ck_assert_ptr_null(adapter);
  ck_assert_ptr_nonnull(error);
  // The first directory path is present in the error message.
  g_autofree char *expected_path = g_strdup_printf(
      "<tt>%s</tt>", TEST_DATA_DIR "/first/rofi-emoji/does-not-exist.sh");
  ck_assert_ptr_nonnull(strstr(error->message, expected_path));
  g_clear_pointer(&error, g_error_free);
}
END_TEST

START_TEST(test_run_clipboard_adapter) {
  // See adapter source code for the behaviors of each scenario.
  char *adapter = TEST_DATA_DIR "/second/rofi-emoji/clipboard-adapter.sh";
  g_autoptr(GError) error = NULL;
  int result;

  //
  // Successful adapter call reads the emoji data correctly.
  //
  result = run_clipboard_adapter(adapter, "verify", "correct", &error);
  ck_assert_msg(result == TRUE, "run_clipboard_adapter returned FALSE: %s",
                error->message);
  ck_assert_ptr_null(error);
  // Sanity check: Wrong emoji contents fails verification.
  result = run_clipboard_adapter(adapter, "verify", "wrong", &error);
  ck_assert_int_eq(result, FALSE);
  g_clear_pointer(&error, g_error_free);

  //
  // Adapter exiting with non-zero exit code is reported as an error.
  //
  result = run_clipboard_adapter(adapter, "fail1", "data", &error);
  ck_assert_int_eq(result, FALSE);
  ck_assert_ptr_nonnull(error);
  ck_assert_int_eq(error->code, RUN_EXITED_WITH_NONZERO_STATUS);
  ck_assert_str_eq(error->message, "clipboard-adapter exited with 1");
  g_clear_pointer(&error, g_error_free);

  result = run_clipboard_adapter(adapter, "fail2", "data", &error);
  ck_assert_int_eq(result, FALSE);
  ck_assert_ptr_nonnull(error);
  ck_assert_int_eq(error->code, RUN_EXITED_WITH_NONZERO_STATUS);
  ck_assert_str_eq(error->message, "clipboard-adapter exited with 2");
  g_clear_pointer(&error, g_error_free);

  //
  // Handles pipes closing early.
  //
  result = run_clipboard_adapter(adapter, "die", "data", &error);
  ck_assert_int_eq(result, FALSE);
  ck_assert_ptr_nonnull(error);
  g_clear_pointer(&error, g_error_free);

  //
  // Failing to execute is an error.
  //
  result =
      run_clipboard_adapter("does-not-exist.sh", "verify", "correct", &error);
  ck_assert_int_eq(result, FALSE);
  ck_assert_ptr_nonnull(error);
  g_clear_pointer(&error, g_error_free);
}
END_TEST

Suite *utils_suite(void) {
  Suite *s;
  TCase *tc_strings;
  TCase *tc_tokenize;
  TCase *tc_codepoint;
  TCase *tc_clipboard;
  TCase *tc_paths;

  s = suite_create("Utils");

  tc_strings = tcase_create("Strings");
  tcase_add_test(tc_strings, test_capitalize);
  tcase_add_test(tc_strings, test_append);
  tcase_add_test(tc_strings, test_appendn);
  tcase_add_test(tc_strings, test_replace);
  tcase_add_test(tc_strings, test_replacen);

  tc_tokenize = tcase_create("Tokenize");
  tcase_add_test(tc_tokenize, test_tokenize_search_simple_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_empty_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_group_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_subgroup_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_complex_query);
  tcase_add_test(tc_tokenize, test_tokenize_search_empty_filters);
  tcase_add_test(tc_tokenize, test_tokenize_search_only_group);
  tcase_add_test(tc_tokenize, test_tokenize_search_repeated_filters);

  tc_codepoint = tcase_create("Codepoint");
  tcase_add_test(tc_codepoint, test_codepoint);

  tc_clipboard = tcase_create("Clipboard");
  tcase_add_test(tc_clipboard, test_find_clipboard_adapter);
  tcase_add_test(tc_clipboard, test_run_clipboard_adapter);

  tc_paths = tcase_create("Paths");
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

  int number_failed;
  Suite *s;
  SRunner *sr;

  s = utils_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_VERBOSE);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
