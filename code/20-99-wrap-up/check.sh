#!/bin/bash
# All checks of the thermostat. Ends with 0 only if everything is all right.
set -euo pipefail

LIMIT_FLASH=20000               # bytes. Chosen by us: today's size plus a reserve
WARNINGS="-std=gnu17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror"
SANITIZERS="-g -fsanitize=address,undefined -fno-sanitize-recover=all"
LOGIC="control.c guard.c saver.c keeper.c heater.c crc16.c button.c device.c history.c ring.c"

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

echo "== static analysis"
cppcheck --quiet --error-exitcode=1 --enable=warning,portability $LOGIC talk.c

echo "== tests on the PC, with sanitizers"
for test in test-keeper test-control; do
    gcc $WARNINGS $SANITIZERS $test.c board-mock.c post-pc.c $LOGIC -o "$out/$test"
    "$out/$test"
done

echo "== firmware"
bash build.sh "$out/fast.elf" -Werror -DMINUTE_MS=600 '-DFIRMWARE_VERSION="bench"'
flash=$(arm-none-eabi-size "$out/fast.elf" | awk 'NR == 2 { print $1 + $2 }')
echo "$flash bytes of flash, at most $LIMIT_FLASH"
[ "$flash" -le "$LIMIT_FLASH" ]

echo "== the whole device"
gcc $WARNINGS bench.c -o "$out/bench"
"$out/bench" bash board.sh "$out/fast.elf" "$out/memory.bin"

echo "ALL CHECKS PASSED"
