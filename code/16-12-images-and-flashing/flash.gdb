target remote | qemu-system-arm -M mps2-an385 -display none -monitor none -serial file:out.txt -semihosting -S -gdb stdio
load
compare-sections
monitor system_reset
continue
