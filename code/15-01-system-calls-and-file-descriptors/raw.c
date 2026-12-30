#include <stdio.h>
#include <string.h>

/* The system call write, without the C library. */
static long raw_write(long fd, const void *data, unsigned long size)
{
#if defined __x86_64__
    long result = 1;                            /* 1 is the number of write */

    __asm__ volatile ("syscall"
                      : "+a" (result)
                      : "D" (fd), "S" (data), "d" (size)
                      : "rcx", "r11", "memory");
    return result;
#elif defined __aarch64__
    register long number __asm__("x8") = 64;    /* on ARM, it is 64 */
    register long result __asm__("x0") = fd;
    register const void *from __asm__("x1") = data;
    register unsigned long count __asm__("x2") = size;

    __asm__ volatile ("svc 0"
                      : "+r" (result)
                      : "r" (number), "r" (from), "r" (count)
                      : "memory");
    return result;
#else
#error "only for x86-64 and ARM64"
#endif
}

int main(void)
{
    const char *text = "straight to the kernel\n";

    printf("result: %ld\n", raw_write(1, text, strlen(text)));
    printf("result: %ld\n", raw_write(99, text, strlen(text)));
    return 0;
}
