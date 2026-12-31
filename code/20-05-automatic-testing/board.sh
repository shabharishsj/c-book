#!/bin/bash
# The "cable" to the board. Here, the board is played by QEMU.
# exec: QEMU takes the place of this script, so that bench can end it.
exec qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio \
    -kernel "$1" 2>/dev/null
