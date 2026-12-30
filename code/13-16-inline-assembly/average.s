        .text
        .globl  average
average:                        # int average(int a, int b)
        leal    (%rdi,%rsi), %eax
        sarl    $1, %eax
        ret
        .section .note.GNU-stack,"",@progbits
