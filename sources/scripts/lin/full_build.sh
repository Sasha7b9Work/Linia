#!/usr/bin/env bash

set -e

cd "$(dirname "$0")"

rm -rf ../../generated/Linia/debug ../../generated/Linia/release

cmake ../../CMakeLists.txt -B../../generated/Linia/debug -G "CodeBlocks - Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug

cmake ../../CMakeLists.txt -B../../generated/Linia/release -G "CodeBlocks - Unix Makefiles" -DCMAKE_BUILD_TYPE=Release

./build.sh