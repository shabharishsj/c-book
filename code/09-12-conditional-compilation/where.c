#include <stdio.h>

int main(void)
{
#if defined(_WIN32)
    printf("Windows\n");
#elif defined(__APPLE__)
    printf("macOS\n");
#elif defined(__linux__)
    printf("Linux\n");
#else
    printf("something else\n");
#endif

    printf("C standard: %ld\n", __STDC_VERSION__);
#ifdef __GNUC__
    printf("a compiler that understands the extensions of GCC\n");
#endif
    return 0;
}
