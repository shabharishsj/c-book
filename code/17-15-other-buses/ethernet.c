#include <stdint.h>
#include <stdio.h>

/* In the network, the higher byte comes first. */
static unsigned int be16(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

static void print_mac(const char *name, const uint8_t *mac)
{
    printf("%s", name);
    for (int i = 0; i < 6; i++) {
        printf("%c%02X", i == 0 ? ' ' : ':', (unsigned)mac[i]);
    }
    printf("\n");
}

int main(void)
{
    const uint8_t frame[] = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x02, 0x00, 0x00, 0x12, 0x34, 0x56, 0x08, 0x00,
        0x45, 0x00, 0x00, 0x1C, 0x00, 0x01, 0x00, 0x00, 0x40, 0x11, 0x00, 0x00,
        192, 168, 1, 50, 192, 168, 1, 255,
        0x13, 0x88, 0x13, 0x89, 0x00, 0x08, 0x00, 0x00
    };
    const uint8_t *ip = frame + 14;

    print_mac("to  ", frame);
    print_mac("from", frame + 6);
    if (be16(frame + 12) == 0x0800 && sizeof frame >= 14 + 20) {
        printf("IPv4 from %u.%u.%u.%u, protocol %u (%s)\n", ip[12], ip[13], ip[14], ip[15],
               ip[9], ip[9] == 17 ? "UDP" : ip[9] == 6 ? "TCP" : "other");
    }
    return 0;
}
