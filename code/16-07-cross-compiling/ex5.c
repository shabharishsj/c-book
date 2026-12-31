#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ALLOC = 1u << 1 };

struct file {
    uint8_t *bytes;
    size_t size;
};

/* Outside of the file, everything is 0. */
static uint32_t get8(const struct file *f, size_t place)
{
    return place < f->size ? f->bytes[place] : 0;
}

static uint32_t get16(const struct file *f, size_t place)
{
    return get8(f, place) | get8(f, place + 1) << 8;
}

static uint32_t get32(const struct file *f, size_t place)
{
    return get16(f, place) | get16(f, place + 2) << 16;
}

static bool read_file(const char *name, struct file *f)
{
    FILE *in = fopen(name, "rb");
    size_t room = 0;
    size_t got = 0;

    if (in == NULL) {
        return false;
    }
    do {
        if (f->size == room) {
            room = room == 0 ? 65536 : room * 2;

            uint8_t *bigger = realloc(f->bytes, room);

            if (bigger == NULL) {
                fclose(in);
                return false;
            }
            f->bytes = bigger;
        }
        got = fread(f->bytes + f->size, 1, room - f->size, in);
        f->size += got;
    } while (got > 0);

    bool ok = !ferror(in);

    fclose(in);
    return ok;
}

static void print_name(const struct file *f, size_t place)
{
    for (uint32_t c = get8(f, place); c != 0; c = get8(f, place)) {
        putchar((int)c);
        place++;
    }
}

static void print_sections(const struct file *f)
{
    size_t table = get32(f, 32);
    size_t entry = get16(f, 46);
    uint32_t count = get16(f, 48);
    size_t names = get32(f, table + get16(f, 50) * entry + 16);

    for (uint32_t i = 0; i < count; i++) {
        size_t place = table + i * entry;

        if ((get32(f, place + 8) & ALLOC) == 0) {
            continue;
        }
        print_name(f, names + get32(f, place));
        printf(" 0x%08X %u\n", (unsigned)get32(f, place + 12),
               (unsigned)get32(f, place + 20));
    }
}

int main(int argc, char *argv[])
{
    struct file f = {0};
    int result = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 FILE\n");
        return 2;
    }
    if (!read_file(argv[1], &f)) {
        fprintf(stderr, "ex5: %s: %s\n", argv[1], strerror(errno));
        result = 1;
    } else if (f.size < 52 || memcmp(f.bytes, "\x7F" "ELF\x01\x01", 6) != 0) {
        fprintf(stderr, "ex5: %s: not a 32-bit ELF file\n", argv[1]);
        result = 1;
    } else {
        print_sections(&f);
    }
    free(f.bytes);
    return result;
}
