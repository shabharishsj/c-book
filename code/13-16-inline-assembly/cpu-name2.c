#include <stdio.h>
#include <string.h>

#if defined(__x86_64__)
#include <cpuid.h>
#endif

static void find_name(char name[13])
{
    strcpy(name, "unknown");
#if defined(__x86_64__)
    unsigned int a = 0;
    unsigned int b = 0;
    unsigned int c = 0;
    unsigned int d = 0;

    if (__get_cpuid(0, &a, &b, &c, &d)) {
        memcpy(name, &b, 4);
        memcpy(name + 4, &d, 4);
        memcpy(name + 8, &c, 4);
        name[12] = '\0';
    }
#endif
}

int main(void)
{
    char name[13] = "";

    find_name(name);
    printf("%s\n", name);
    return 0;
}
