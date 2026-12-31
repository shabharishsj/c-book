target remote | qemu-system-arm -M mps2-an385 -display none -monitor none -serial null -semihosting -S -gdb stdio -kernel who.elf
break main
continue
set debug remote 1
print/x *(unsigned int *)0
print/x $pc
