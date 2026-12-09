ACLOCAL_AMFLAGS = -I m4
plugindir = $(ROFI_PLUGIN_INSTALL_DIR)

# rofi's pluginsdir is outside --prefix; keep distcheck inside it.
AM_DISTCHECK_CONFIGURE_FLAGS = --with-rofi-plugindir='$${libdir}/rofi'

plugin_LTLIBRARIES = emoji.la

dist_pkgdata_DATA = all_emojis.txt README.md LICENSE
dist_pkgdata_SCRIPTS = clipboard-adapter.sh
EXTRA_DIST = tests/rofi_stubs.h tests/data-dirs

AM_CFLAGS += $(WARN_CFLAGS) $(DEVELOPMENT_FLAGS)
AM_LDFLAGS = $(DEVELOPMENT_FLAGS)
AM_TESTS_ENVIRONMENT = ASAN_OPTIONS='detect_leaks=1:abort_on_error=1'; export ASAN_OPTIONS;

AM_CPPFLAGS = $(GLIB_CFLAGS) $(ROFI_CFLAGS) $(CAIRO_CFLAGS) \
							-DGLIB_VERSION_MIN_REQUIRED=GLIB_VERSION_2_68 \
							-DGLIB_VERSION_MAX_ALLOWED=GLIB_VERSION_2_68
# Note: Cairo does not need to be linked; we don't use it. Flags must be
# included because Rofi `#include <cairo.h>`.
DEP_LIBS = $(GLIB_LIBS) $(ROFI_LIBS)

# All plugin code, except the entry point. Linked into both the plugin and
# the tests, so every file is only compiled once.
noinst_LTLIBRARIES = libemoji.la
libemoji_la_SOURCES = \
	 src/actions.c \
	 src/emoji.c \
	 src/formatter.c \
	 src/loader.c \
	 src/menu.c \
	 src/private_data.c \
	 src/search.c \
	 src/utils.c
noinst_HEADERS = $(libemoji_la_SOURCES:.c=.h) src/plugin.h

emoji_la_SOURCES = src/plugin.c
emoji_la_LIBADD = libemoji.la $(DEP_LIBS)
emoji_la_LDFLAGS = -module -avoid-version

if HAVE_CHECK
# Programs only exist for tests, so these defaults only affect them.
AM_CPPFLAGS += $(CHECK_CFLAGS) -DTEST_DATA_DIR='"$(abs_top_srcdir)/tests/data-dirs"'
LDADD = libemoji.la $(CHECK_LIBS) $(DEP_LIBS)

check_PROGRAMS = \
		tests/check_utils \
		tests/check_emoji \
		tests/check_loader \
		tests/check_search \
		tests/check_plugin
TESTS = $(check_PROGRAMS)

# Note: tests/check_<x>'s sources default to tests/check_<x>.c; only list extras.

# Needs rofi_stubs.c
tests_check_search_SOURCES = tests/check_search.c tests/rofi_stubs.c

# check_plugin looks up `mode` at runtime, so plugin.c must be linked in
# directly. A per-target flag makes Automake build a separate object for it.
tests_check_plugin_SOURCES = tests/check_plugin.c src/plugin.c tests/rofi_stubs.c
tests_check_plugin_CPPFLAGS = $(AM_CPPFLAGS)
endif
