#ifndef ROFI_STUBS_H
#define ROFI_STUBS_H

#include <glib.h>

char **_set_rofi_args(char **strv);

void _expect_rofi_output(const char *format, const char *string,
                         int selected_line, const char *filter);

#endif // ROFI_STUBS_H
