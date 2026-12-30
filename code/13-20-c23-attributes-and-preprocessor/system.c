#include <stdio.h>

#ifdef _WIN32
#define SYSTEM "Windows"
#elifdef __APPLE__
#define SYSTEM "macOS"
#elifdef __linux__
#define SYSTEM "Linux"
#else
#define SYSTEM "something else"
#warning "this system was never tested"
#endif

#if __has_include(<threads.h>)
#define THREADS "threads.h is there"
#else
#define THREADS "no threads.h"
#endif

int main(void)
{
    printf("%s, %s\n", SYSTEM, THREADS);
    return 0;
}
