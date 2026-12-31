target remote :47312
backtrace
print measured
print/x *(unsigned int *)0x40000000
print/x *(unsigned int *)0x4000000c
print/x *(unsigned int *)0xE000E200
print/x *(unsigned int *)0xE000E100
set var *(unsigned int *)0xE000E100 = 1 << 8
continue
