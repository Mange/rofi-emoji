#include <check.h>
#include <glib.h>
#include <stdlib.h>

#include "../src/emoji.h"

START_TEST(test_new_autoptr) {
  char *keywords[4] = {"kw1", "kw2 - electric buggaloo", NULL};

  // Accepts owned data
  // clang-format off
  g_autoptr(Emoji) emoji = emoji_new_owned(
    g_strdup("😀"),
    g_strdup("smiling"),
    g_strdup("people"),
    g_strdup("faces"),
    g_strdupv(keywords)
  );
  // clang-format on

  ck_assert_str_eq(emoji->bytes, "😀");
  ck_assert_str_eq(emoji->name, "smiling");
  ck_assert_str_eq(emoji->group, "people");
  ck_assert_str_eq(emoji->subgroup, "faces");
  ck_assert_str_eq(emoji->keywords[0], "kw1");
  ck_assert_str_eq(emoji->keywords[1], "kw2 - electric buggaloo");
  ck_assert_ptr_eq(emoji->keywords[2], NULL);
}
END_TEST

START_TEST(test_from_autoptr) {
  char *bytes = "😀";
  char *name = "smiling";
  char *group = "people";
  char *subgroup = "faces";
  const char *keywords[4] = {"kw1", "kw2", NULL};

  // Accepts borrowed data
  g_autoptr(Emoji) emoji = emoji_new(bytes, name, group, subgroup, keywords);

  // Data is copied.
  bytes = "X";
  name = "Y";
  group = "Z";
  subgroup = "W";
  keywords[0] = "A";
  keywords[1] = "B";

  ck_assert_str_eq(emoji->bytes, "😀");
  ck_assert_str_eq(emoji->name, "smiling");
  ck_assert_str_eq(emoji->group, "people");
  ck_assert_str_eq(emoji->subgroup, "faces");
  ck_assert_str_eq(emoji->keywords[0], "kw1");
  ck_assert_str_eq(emoji->keywords[1], "kw2");
  ck_assert_ptr_eq(emoji->keywords[2], NULL);
}
END_TEST

static Suite *emoji_suite(void) {
  Suite *s;
  TCase *tc_model;

  s = suite_create("Emoji");
  tc_model = tcase_create("Model");

  tcase_add_test(tc_model, test_new_autoptr);
  tcase_add_test(tc_model, test_from_autoptr);
  suite_add_tcase(s, tc_model);

  return s;
}

int main(void) {
  size_t number_failed;
  Suite *s;
  SRunner *sr;

  s = emoji_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_VERBOSE);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
