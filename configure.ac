AC_INIT([rofi-emoji], [4.1.0], [https://github.com/Mange/rofi-emoji],[],[https://github.com/Mange/rofi-emoji/issues])

# autoconf-archive is required; if AX_ macros are not found, fail with a message.
m4_pattern_forbid([^AX_])

AC_CONFIG_HEADERS([config.h])


AC_CONFIG_MACRO_DIRS([m4])
dnl ---------------------------------------------------------------------
dnl Setup automake to be silent and in foreign mode.
dnl We want xz distribution
dnl ---------------------------------------------------------------------
AM_INIT_AUTOMAKE([-Wall -Werror foreign subdir-objects dist-xz])
AM_SILENT_RULES([yes])

dnl ---------------------------------------------------------------------
dnl  Check for compiler
dnl ---------------------------------------------------------------------
AC_PROG_CC([clang gcc cc])

dnl ---------------------------------------------------------------------
dnl C to Object rules.
dnl ---------------------------------------------------------------------
AM_PROG_CC_C_O

dnl ---------------------------------------------------------------------
dnl System extensions
dnl ---------------------------------------------------------------------
AC_USE_SYSTEM_EXTENSIONS

dnl ---------------------------------------------------------------------
dnl Static libraries programs
dnl ---------------------------------------------------------------------
AM_PROG_AR

dnl ---------------------------------------------------------------------
dnl Base CFLAGS
dnl ---------------------------------------------------------------------
AM_CFLAGS="-Wall -Wextra -fvisibility=hidden"

AX_APPEND_COMPILE_FLAGS(
  [-Wparentheses -pedantic -Wunreachable-code -Wmissing-prototypes -Wstrict-prototypes -Wshadow -Wmissing-variable-declarations],
  [WARN_CFLAGS],
  [-Werror],
)
AC_SUBST([WARN_CFLAGS])

dnl ---------------------------------------------------------------------
dnl Check dependencies
dnl ---------------------------------------------------------------------
PKG_PROG_PKG_CONFIG


dnl ---------------------------------------------------------------------
dnl PKG_CONFIG based dependencies
dnl ---------------------------------------------------------------------
PKG_CHECK_MODULES([glib],     [glib-2.0 >= 2.68 gio-unix-2.0 gmodule-2.0 ])
PKG_CHECK_MODULES([cairo],    [cairo])
PKG_CHECK_MODULES([rofi],     [rofi])

dnl ---------------------------------------------------------------------
dnl Testing
dnl ---------------------------------------------------------------------
PKG_HAVE_WITH_MODULES([CHECK], [check])

dnl ---------------------------------------------------------------------
dnl Arguments
dnl ---------------------------------------------------------------------
AC_ARG_WITH([rofi-plugindir],
  [AS_HELP_STRING([--with-rofi-plugindir=DIR],
    [where to install the plugin @<:@default: rofi pluginsdir from pkg-config@:>@])],
  [rofi_PLUGIN_INSTALL_DIR="$withval"],
  [rofi_PLUGIN_INSTALL_DIR="`$PKG_CONFIG --variable=pluginsdir rofi`"])
AC_SUBST([rofi_PLUGIN_INSTALL_DIR])

AC_ARG_ENABLE([development],
  [AS_HELP_STRING([--enable-development],
    [Enable development mode, which enables sanitizers and extra warnings/errors])],
  [enable_development="$enableval"],
  [enable_development=no])

AS_IF([test "x$enable_development" = "xyes"], [
  DEVELOPMENT_FLAGS="-g -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
  AX_APPEND_FLAG([-Werror], [WARN_CFLAGS])
])
AC_SUBST([DEVELOPMENT_FLAGS])

LT_INIT([disable-static])

dnl ---------------------------------------------------------------------
dnl Add extra compiler flags
dnl ---------------------------------------------------------------------
AC_SUBST([AM_CFLAGS])

AC_CONFIG_FILES([Makefile ])
AC_OUTPUT
