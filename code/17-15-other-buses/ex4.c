#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 1518, HEADER = 14, UDP = 17, TCP = 6 };

static unsigned int be16(const uint8_t *b)
{
    return (unsigned)b[0] << 8 | b[1];
}

/* The number of bytes, or -1. */
static int parse(const char *line, uint8_t *bytes)
{
    size_t digits = 0;

    while (isxdigit((unsigned char)line[digits])) {
        digits++;
    }
    if (digits == 0 || digits % 2 != 0 || digits > 2 * MOST
        || (line[digits] != '\n' && line[digits] != '\0')) {
        return -1;
    }
    for (size_t i = 0; i < digits / 2; i++) {
        unsigned int byte = 0;

        sscanf(line + 2 * i, "%2x", &byte);
        bytes[i] = (uint8_t)byte;
    }
    return (int)(digits / 2);
}

static void print_address(const uint8_t *a)
{
    printf("%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
}

static void print_ipv4(const uint8_t *ip, int size)
{
    int header = size >= 20 ? (ip[0] & 15) * 4 : 0;
    const uint8_t *inner = ip + header;

    if (size < 20 || ip[0] >> 4 != 4 || header < 20 || header > size
        || ((ip[9] == UDP || ip[9] == TCP) && size - header < 8)
        || (ip[9] == UDP && be16(inner + 4) < 8)) {
        printf("broken IPv4\n");
        return;
    }
    printf("IPv4 ");
    print_address(ip + 12);
    printf(" -> ");
    print_address(ip + 16);
    if (ip[9] == UDP) {
        printf(" UDP %u -> %u, %u bytes\n", be16(inner), be16(inner + 2), be16(inner + 4) - 8);
    } else if (ip[9] == TCP) {
        printf(" TCP %u -> %u\n", be16(inner), be16(inner + 2));
    } else {
        printf(" protocol %u\n", ip[9]);
    }
}

int main(void)
{
    static char line[2 * MOST + 10];
    static uint8_t frame[MOST];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int size = parse(line, frame);

        number++;
        if (size == -1) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        if (size < HEADER) {
            printf("too short\n");
            continue;
        }

        unsigned int type = be16(frame + 12);

        if (type == 0x0800) {
            print_ipv4(frame + HEADER, size - HEADER);
        } else if (type == 0x0806) {
            printf("ARP\n");
        } else {
            printf("type %04X\n", type);
        }
    }
    return 0;
}
