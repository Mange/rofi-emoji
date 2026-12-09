#!/bin/sh
set -eu

autoreconf -i
mkdir -p build-dev
cd build-dev
../configure --enable-option-checking=fatal --enable-development "$@"
make all-am check VERBOSE=1
