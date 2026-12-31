#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void show(const char *name, uint16_t port)
{
    unsigned char bytes[2];

    memcpy(bytes, &port, sizeof bytes);
    printf("%-12s %02x %02x\n", name, bytes[0], bytes[1]);
}

int main(void)
{
    show("5000", 5000);
    show("htons(5000)", htons(5000));
    printf("without htons, 5000 becomes port %u\n", (unsigned)ntohs(5000));
    return 0;
}
