target remote | qemu-system-arm -M mps2-an385 -display none -monitor none -serial null -semihosting -S -gdb stdio -kernel who.elf
break main
continue
watch limit
continue
backtrace
print place
print &samples[4]
print &limit

