#include <stdio.h>
#include <string.h>

static void compare(const char *a, const char *b)
{
    int result = strcmp(a, b);

    printf("%s is %s than %s\n", a, result < 0 ? "older" : "newer", b);
}

int main(void)
{
    compare("1.2.0", "1.3.0");
    compare("1.9.0", "1.10.0");
    return 0;
}
