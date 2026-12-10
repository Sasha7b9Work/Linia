#!/usr/bin/env bash

set -e

cd "$(dirname "$0")"

git pull

for CONFIG in debug release; do
    echo "=== Building $CONFIG ==="
    cmake --build ../../generated/Linia/$CONFIG -- -j$(nproc)
done

for CONFIG in debug release; do
    DST=../../generated/Linia/$CONFIG/Linia2
    rm -rf $DST/resources
    cp -r ../../../files/resources $DST/resources
    if [ ! -f $DST/library_std.json ]; then
        echo "=== Copying library_std.json to $CONFIG ==="
        cp ../../../files/library_std.json $DST/library_std.json
    fi
done