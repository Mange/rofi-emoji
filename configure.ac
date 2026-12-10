AC_INIT([rofi-emoji], [4.1.0], [https://github.com/Mange/rofi-emoji],[],[https://github.com/Mange/rofi-emoji/issues])

# autoconf-archive is required; if AX_ macros are not found, fail with a message.
m4_pattern_forbid([^AX_])

AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIRS([m4])
AC_CONFIG_AUX_DIR([build-aux])

dnl ---------------------------------------------------------------------
dnl Setup automake to be silent and in foreign mode.
dnl We want xz distribution
dnl ---------------------------------------------------------------------
AM_INIT_AUTOMAKE([-Wall -Werror foreign subdir-objects dist-xz])
AM_SILENT_RULES([yes])

AC_PROG_CC
AC_USE_SYSTEM_EXTENSIONS
AM_PROG_AR

dnl ---------------------------------------------------------------------
dnl Base CFLAGS
dnl ---------------------------------------------------------------------
AM_CFLAGS="-Wall -Wextra -fvisibility=hidden"

AX_APPEND_COMPILE_FLAGS(
  [-Wparentheses -pedantic -Wunreachable-code -Wmissing-prototypes -Wstrict-prototypes -Wshadow -Wmissing-variable-declarations -Wswitch],
  [WARN_CFLAGS],
  [-Werror],
)
AC_SUBST([WARN_CFLAGS])

dnl ---------------------------------------------------------------------
dnl Check dependencies
dnl ---------------------------------------------------------------------
PKG_PROG_PKG_CONFIG
PKG_CHECK_MODULES([GLIB],     [glib-2.0 >= 2.68 gio-2.0 gmodule-2.0 ])
PKG_CHECK_MODULES([CAIRO],    [cairo])
PKG_CHECK_MODULES([ROFI],     [rofi])

dnl ---------------------------------------------------------------------
dnl Arguments
dnl ---------------------------------------------------------------------
AC_ARG_WITH([check],
  [AS_HELP_STRING([--with-check],
    [build the test suite using Check @<:@default=auto@:>@])],
  [],
  [with_check=auto])
AS_CASE([$with_check],
  [yes],  [PKG_CHECK_MODULES([CHECK], [check])],
  [auto], [PKG_CHECK_MODULES([CHECK], [check], [with_check=yes], [with_check=no])])
AM_CONDITIONAL([HAVE_CHECK], [test "x$with_check" = "xyes"])

AC_ARG_WITH([rofi-plugindir],
  [AS_HELP_STRING([--with-rofi-plugindir=DIR],
    [where to install the plugin @<:@default: rofi pluginsdir from pkg-config@:>@])],
  [ROFI_PLUGIN_INSTALL_DIR="$withval"],
  [PKG_CHECK_VAR([ROFI_PLUGIN_INSTALL_DIR], [rofi], [pluginsdir], [], [
    AC_MSG_ERROR([rofi pluginsdir not found via pkg-config; pass --with-rofi-plugindir=DIR])
  ])]
)
AC_SUBST([ROFI_PLUGIN_INSTALL_DIR])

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
AC_SUBST([AM_CFLAGS])
AC_CONFIG_FILES([Makefile])
AC_OUTPUT
