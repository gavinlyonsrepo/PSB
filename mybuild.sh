#!/bin/sh
# script to build game
# stop on error
set -e

# default to Release, pass "Debug" as arg
BUILD_TYPE="${1:-Release}"

# remove old build
rm -rf build

# build
cmake -B build -S . -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build build --parallel

# run game - optional
#cd build
#./petscii_sequel
