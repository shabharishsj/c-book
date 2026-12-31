#!/bin/bash
# From the source to the finished device. Ends with 0 only if everything is all right.
set -euo pipefail
for preset in host chip experiment; do
    cmake --preset $preset > /dev/null
done
echo "== the PC: build and tests"
cmake --build --preset host > /dev/null
ctest --preset host | grep 'tests passed'
echo "== the firmware"
cmake --build --preset chip | grep -E 'flash|ram'
cmake --build --preset experiment > /dev/null
echo "== the complete device"
./build/host/bench board.sh build/experiment/firmware.elf
echo "READY FOR DELIVERY"
