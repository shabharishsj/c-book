#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *p = "  red,  green ;blue";
    const char *gaps = " ,;";

    p += strspn(p, gaps);
    while (*p != '\0') {
        size_t length = strcspn(p, gaps);

        printf("[%.*s]\n", (int)length, p);
        p += length;
        p += strspn(p, gaps);
    }
    return 0;
}
