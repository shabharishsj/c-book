#include <stdio.h>
#include <string.h>

#include "sha256.h"

static void show(const char *text)
{
    uint8_t hash[SHA256_SIZE];

    sha256(text, strlen(text), hash);
    for (int i = 0; i < SHA256_SIZE; i++) {
        printf("%02x", hash[i]);
    }
    printf("  %s\n", text);
}

int main(void)
{
    show("open the door");
    show("open the doos");
    show("");
    return 0;
}
