#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    const char *text = "65616";
    unsigned short port = (unsigned short)strtol(text, &end, 10);

    if (end == text || *end != '\0' || port > 65535) {
        printf("not a port\n");
        return 1;
    }
    printf("port %d\n", port);
    return 0;
}
