#!/bin/sh
# Run this script in order to compile the plugin and run it in Rofi. This
# allows you to test this plugin while developing without having to `make
# install` it on every change, which would also clobber any OS-managed
# files if you have it installed that way.
set -eu

[ ! -f configure ] && autoreconf -i
[ ! -d build ] && mkdir build

cd build
[ ! -e .xdg ] && mkdir .xdg && ln -s ../.. .xdg/rofi-emoji
[ ! -f config.h ] && ../configure CFLAGS="-g -fsanitize=address,undefined"

make

if [ -z "${XDG_DATA_DIRS:-}" ]; then
  xdg_data_dirs="$(pwd)/.xdg"
else
  xdg_data_dirs="$(pwd)/.xdg:${XDG_DATA_DIRS}"
fi

# Rofi itself is not built with ASan, so the runtime must be preloaded before
# the plugin is dlopen'ed. Take the exact paths the plugin was linked against.
sanitizer_libs="$(ldd .libs/emoji.so | awk '/lib(asan|ubsan)\.so/ { print $3 }' | paste -sd:)"

LD_PRELOAD="$sanitizer_libs" \
  ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" \
  XDG_DATA_DIRS="$xdg_data_dirs" \
  rofi \
  -plugin-path "$(pwd)/.libs" \
  -modi emoji \
  -show emoji \
  "$@"
