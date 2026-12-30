#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *p = "  red,  green ;blue,,  dark grey ";

    for (;;) {
        p += strspn(p, " ");                    /* spaces in front */

        size_t length = strcspn(p, ",;");       /* up to the separator */
        size_t end = length;

        while (end > 0 && p[end - 1] == ' ') {  /* spaces behind */
            end--;
        }
        printf("[%.*s]\n", (int)end, p);
        p += length;
        if (*p == '\0') {
            break;
        }
        p++;                                    /* exactly one separator */
    }
    return 0;
}
