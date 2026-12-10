#!/bin/sh
#!/bin/sh
set -e

BUILD_TYPE="${1:-Release}"   # default to Release, pass "Debug" as arg

rm -rf build
cmake -B build -S . -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build build --parallel
cd build
./petscii_sequel
