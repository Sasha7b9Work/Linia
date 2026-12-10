#!/usr/bin/env bash

set -e

cd "$(dirname "$0")"

git pull

for CONFIG in debug release; do
    echo "=== Building $CONFIG ==="
    cmake --build ../../generated/Linia/$CONFIG -- -j$(nproc)
done

for CONFIG in debug release; do
    rm -rf ../../generated/Linia/$CONFIG/Linia2/resources
    cp -r ../../../files/resources ../../generated/Linia/$CONFIG/Linia2/resources
done