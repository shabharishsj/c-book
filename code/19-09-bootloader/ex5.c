#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 4096, HEADER = 16, PLACE = 0x4100 };

static uint32_t read_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint32_t crc32(const unsigned char *p, size_t size)
{
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < size; i++) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
        }
    }
    return ~crc;
}

/* All bytes of the input. false: something is wrong. */
static bool read_bytes(unsigned char bytes[], size_t *count)
{
    char text[4] = "";

    while (scanf("%3s", text) == 1) {
        char *end = NULL;
        unsigned long value = strtoul(text, &end, 16);

        if (strlen(text) != 2 || end != text + 2 || *count == MOST) {
            return false;
        }
        bytes[*count] = (unsigned char)value;
        (*count)++;
    }
    return *count >= HEADER;
}

/* The two first words. Returns whether both are right. */
static bool check_start(const unsigned char *program, uint32_t size)
{
    if (size < 8) {
        printf("too small\n");
        return false;
    }

    uint32_t stack = read_u32(program);
    uint32_t reset = read_u32(program + 4);
    bool stack_ok = stack > 0x20000000 && stack <= 0x20005000 && stack % 8 == 0;
    bool reset_ok = reset % 2 == 1 && reset >= PLACE && reset - PLACE < size;

    printf("stack 0x%08x %s\n", (unsigned int)stack, stack_ok ? "ok" : "WRONG");
    printf("reset 0x%08x %s\n", (unsigned int)reset, reset_ok ? "ok" : "WRONG");
    return stack_ok && reset_ok;
}

int main(void)
{
    static unsigned char bytes[MOST];
    size_t count = 0;

    if (!read_bytes(bytes, &count)) {
        fprintf(stderr, "wrong input\n");
        return 2;
    }
    if (read_u32(bytes) != 0x31474D49) {
        printf("no image\n");
        return 1;
    }

    uint32_t size = read_u32(bytes + 8);
    uint32_t wanted = read_u32(bytes + 12);

    printf("version %u\nsize %u\n", (unsigned int)read_u32(bytes + 4), (unsigned int)size);
    if (size != count - HEADER) {
        printf("crc: size is wrong, %zu bytes found\n", count - HEADER);
        return 1;
    }

    uint32_t crc = crc32(bytes + HEADER, size);
    bool ok = crc == wanted;

    if (ok) {
        printf("crc %08x ok\n", (unsigned int)crc);
    } else {
        printf("crc %08x WRONG, calculated %08x\n", (unsigned int)wanted, (unsigned int)crc);
    }
    ok = check_start(bytes + HEADER, size) && ok;
    return ok ? 0 : 1;
}
