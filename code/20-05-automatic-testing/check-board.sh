#!/bin/bash
set -euo pipefail
gcc -std=gnu17 -Wall -Wextra -Werror bench.c -o bench
bash build-firmware.sh device.c good.elf
./bench bash board.sh good.elf
