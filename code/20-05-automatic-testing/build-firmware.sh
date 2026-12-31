#!/bin/bash
# Usage: build-firmware.sh DEVICE.c OUTPUT.elf
set -euo pipefail
arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -Wall -Wextra -Werror \
    -ffreestanding -nostdlib -T placement.ld startup.c say.c "$1" -lgcc -o "$2"
