#include <stdio.h>
#include <string.h>

int main(void)
{
    char text[20] = "rain";

    /* glibc has no strncat_s, and the length is right.
       NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.*) */
    strncat(text, " and sun", sizeof text - strlen(text) - 1);
    printf("%s\n", text);
    return 0;
}
