#include <stddef.h>
#include <stdio.h>
#include <string.h>

struct packet {
    char kind;
    int length;
};

int main(void)
{
    unsigned char buffer[sizeof(struct packet)];
    struct packet p = {'A', 1000};
    int length = 0;

    memset(buffer, 0, sizeof buffer);
    memcpy(buffer, &p.kind, sizeof p.kind);
    memcpy(buffer + offsetof(struct packet, length), &p.length, sizeof p.length);

    memcpy(&length, buffer + 1, sizeof length);
    printf("%d\n", length);
    return 0;
}
