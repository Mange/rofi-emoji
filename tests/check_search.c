#include <check.h>
#include <glib.h>
#include <stdlib.h>

#include "../src/emoji.h"
#include "../src/search.h"
#include "../src/utils.h"

void emoji_free_callback(void *emoji) { emoji_free((Emoji *)emoji); }

Emoji *example_emoji(char *bytes, char *name, char *group, char *subgroup,
                     char *keywords) {
  return emoji_new(g_strdup(bytes), g_strdup(name), g_strdup(group),
                   g_strdup(subgroup), g_strsplit(keywords, "|", -1));
}

// Count number of items in a NULL-terminated pointer array. (Not to be confused
// with a GLib GPtrArray or GArray).
static size_t count_nt_ptr_array(void **const arr) {
  size_t count;
  for (count = 0; arr[count] != NULL; count++) {
  }
  return count;
}
#define NT_PTR_ARRAY_COUNT(arr) count_nt_ptr_array((void **)(arr))

START_TEST(test_search_init) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);

  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);
  g_ptr_array_add(pd->emojis,
                  example_emoji("😀", "grinning face", "Smileys & Emotion",
                                "face-smiling", "face|grin"));

  ck_assert_ptr_null(pd->search_matcher_strings);
  emoji_search_init(pd);
  ck_assert_ptr_nonnull(pd->search_matcher_strings);

  ck_assert_int_eq(g_strv_length(pd->search_matcher_strings), 1);
  // Normalized matcher string built from the important data.
  ck_assert_str_eq(pd->search_matcher_strings[0],
                   "😀 grinning face face, grin");

  emoji_search_destroy(pd);
  ck_assert_ptr_null(pd->search_matcher_strings);

  g_ptr_array_free(pd->emojis, TRUE);
  g_free(pd);
}
END_TEST

START_TEST(test_search_get_display_value) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  char *dv;

  pd->format = "format: {name}";
  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);

  g_ptr_array_add(pd->emojis, example_emoji("😀", ":)", "X", "Y", "Z"));
  g_ptr_array_add(pd->emojis, example_emoji("😃", ":D", "X", "Y", "Z"));

  // Out of bounds returns a new empty string.
  dv = emoji_search_get_display_value(pd, 2);
  ck_assert_ptr_nonnull(dv);
  ck_assert_str_eq(dv, "");
  g_free(dv);

  // Using format assigned to the EmojiModePrivateData.
  dv = emoji_search_get_display_value(pd, 0);
  ck_assert_ptr_nonnull(dv);
  ck_assert_str_eq(dv, "format: :)");
  g_free(dv);

  // Default format is used when pd->format is NULL or empty.
  pd->format = "";
  dv = emoji_search_get_display_value(pd, 1);
  ck_assert_ptr_nonnull(dv);
  ck_assert_str_eq(
      dv, "😃 <span weight='bold'>:D</span> <span size='small'>(Z)</span>");
  g_free(dv);

  pd->format = NULL;
  dv = emoji_search_get_display_value(pd, 1);
  ck_assert_ptr_nonnull(dv);
  ck_assert_str_eq(
      dv, "😃 <span weight='bold'>:D</span> <span size='small'>(Z)</span>");
  g_free(dv);

  g_ptr_array_free(pd->emojis, TRUE);
  emoji_search_destroy(pd);
  g_free(pd);
}
END_TEST

START_TEST(test_search_preprocess_input) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  char *result;

  // Preprocessing sets up group and subgroup matchers and returns the remaining
  // query string.
  result = emoji_search_preprocess_input(pd, "hello @world #wow");
  ck_assert_str_eq(result, "hello");

  ck_assert_ptr_nonnull(pd->group_matchers);
  ck_assert_int_eq(NT_PTR_ARRAY_COUNT(pd->group_matchers), 1);
  ck_assert_str_eq(g_regex_get_pattern(pd->group_matchers[0]->regex), "world");

  ck_assert_ptr_nonnull(pd->subgroup_matchers);
  ck_assert_int_eq(NT_PTR_ARRAY_COUNT(pd->subgroup_matchers), 1);
  ck_assert_str_eq(g_regex_get_pattern(pd->subgroup_matchers[0]->regex), "wow");

  // Preprocessing again frees the previous matchers.
  g_free(result);
  result = emoji_search_preprocess_input(pd, "hello there");
  ck_assert_str_eq(result, "hello there");
  ck_assert_ptr_null(pd->group_matchers);
  ck_assert_ptr_null(pd->subgroup_matchers);

  g_free(result);
  emoji_search_destroy(pd);
  g_free(pd);
}
END_TEST

START_TEST(test_search_token_match_simple) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  int result;

  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);
  g_ptr_array_add(pd->emojis, example_emoji(":)", "simple smile", "", "", ""));
  g_ptr_array_add(pd->emojis, example_emoji(":D", "big smile", "", "", ""));
  emoji_search_init(pd);

  char *query = emoji_search_preprocess_input(pd, "simple");
  rofi_int_matcher **tokens = helper_tokenize(query, TRUE);

  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 0), TRUE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 1), FALSE);

  helper_tokenize_free(tokens);
  g_free(query);

  emoji_search_destroy(pd);
  g_ptr_array_free(pd->emojis, TRUE);
  g_free(pd);
}
END_TEST

START_TEST(test_search_token_match_out_of_bounds) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  int result;

  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);
  g_ptr_array_add(pd->emojis, example_emoji(":)", "simple smile", "", "", ""));
  g_ptr_array_add(pd->emojis, example_emoji(":D", "big smile", "", "", ""));
  emoji_search_init(pd);

  char *query = emoji_search_preprocess_input(pd, "smile");
  rofi_int_matcher **tokens = helper_tokenize(query, TRUE);

  // Out of bounds returns FALSE in all cases.
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 2), FALSE);

  helper_tokenize_free(tokens);
  g_free(query);

  emoji_search_destroy(pd);
  g_ptr_array_free(pd->emojis, TRUE);
  g_free(pd);
}
END_TEST

START_TEST(test_search_token_match_group) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  int result;

  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);
  g_ptr_array_add(pd->emojis,
                  example_emoji(":)", "simple smile", "Smilies", "Human", ""));
  g_ptr_array_add(pd->emojis,
                  example_emoji("OwO", "what's this", "Smilies", "Lewd", ""));
  g_ptr_array_add(pd->emojis, example_emoji("(◠‿◠)", "content smile", "Kaomoji",
                                            "Human", ""));
  emoji_search_init(pd);

  char *query = emoji_search_preprocess_input(pd, "smile @kao");
  rofi_int_matcher **tokens = helper_tokenize(query, TRUE);

  // First emoji does not match since the group does not match. Only the last
  // one matches.
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 0), FALSE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 1), FALSE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 2), TRUE);

  helper_tokenize_free(tokens);
  g_free(query);

  emoji_search_destroy(pd);
  g_ptr_array_free(pd->emojis, TRUE);
  g_free(pd);
}
END_TEST

START_TEST(test_search_token_match_subgroup) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  int result;

  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);
  g_ptr_array_add(pd->emojis,
                  example_emoji(":)", "simple smile", "Smilies", "Human", ""));
  g_ptr_array_add(pd->emojis,
                  example_emoji("OwO", "what's this", "Smilies", "Lewd", ""));
  g_ptr_array_add(pd->emojis, example_emoji("(◠‿◠)", "content smile", "Kaomoji",
                                            "Human", ""));
  emoji_search_init(pd);

  char *query = emoji_search_preprocess_input(pd, "#lew");
  rofi_int_matcher **tokens = helper_tokenize(query, TRUE);

  // Only the second emoji matches because of the subgroup filter.
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 0), FALSE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 1), TRUE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 2), FALSE);

  helper_tokenize_free(tokens);
  g_free(query);

  emoji_search_destroy(pd);
  g_ptr_array_free(pd->emojis, TRUE);
  g_free(pd);
}
END_TEST

START_TEST(test_search_token_match_group_and_subgroup) {
  EmojiModePrivateData *pd = g_new0(EmojiModePrivateData, 1);
  int result;

  pd->emojis = g_ptr_array_new_with_free_func(emoji_free_callback);
  g_ptr_array_add(pd->emojis,
                  example_emoji(":)", "simple smile", "Smilies", "Human", ""));
  g_ptr_array_add(pd->emojis,
                  example_emoji("OwO", "what's this", "Smilies", "Lewd", ""));
  g_ptr_array_add(pd->emojis, example_emoji("(◠‿◠)", "content smile", "Kaomoji",
                                            "Human", ""));
  emoji_search_init(pd);

  char *query = emoji_search_preprocess_input(pd, "@Smi #Hum");
  rofi_int_matcher **tokens = helper_tokenize(query, TRUE);

  // Only the first emoji matches because of the group and subgroup filters.
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 0), TRUE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 1), FALSE);
  ck_assert_int_eq(emoji_search_token_match(pd, tokens, 2), FALSE);

  helper_tokenize_free(tokens);
  g_free(query);

  emoji_search_destroy(pd);
  g_ptr_array_free(pd->emojis, TRUE);
  g_free(pd);
}
END_TEST

Suite *utils_suite(void) {
  Suite *s;
  TCase *tc_core;
  TCase *tc_matcher;

  s = suite_create("Search");

  tc_core = tcase_create("Core");
  tcase_add_test(tc_core, test_search_init);
  tcase_add_test(tc_core, test_search_get_display_value);
  tcase_add_test(tc_core, test_search_preprocess_input);

  tc_matcher = tcase_create("Matcher");
  tcase_add_test(tc_matcher, test_search_token_match_simple);
  tcase_add_test(tc_matcher, test_search_token_match_out_of_bounds);
  tcase_add_test(tc_matcher, test_search_token_match_group);
  tcase_add_test(tc_matcher, test_search_token_match_subgroup);
  tcase_add_test(tc_matcher, test_search_token_match_group_and_subgroup);

  suite_add_tcase(s, tc_core);
  suite_add_tcase(s, tc_matcher);

  return s;
}

int main(void) {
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
