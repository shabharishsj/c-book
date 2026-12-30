#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PER_LINE = 16, START = 256 };

/* ---- showing: these functions only borrow the data ---- */

static void dump_line(size_t place, const unsigned char *data, size_t count)
{
    printf("%08zx  ", place);
    for (size_t i = 0; i < PER_LINE; i++) {
        if (i < count) {
            printf("%02x ", (unsigned int)data[i]);
        } else {
            printf("   ");
        }
        if (i == PER_LINE / 2 - 1) {
            printf(" ");
        }
    }
    printf(" |");
    for (size_t i = 0; i < count; i++) {
        printf("%c", data[i] >= 32 && data[i] <= 126 ? data[i] : '.');
    }
    printf("|\n");
}

/* Shows size bytes. first_place is the number shown for the first one. */
static void dump(const void *data, size_t size, size_t first_place)
{
    const unsigned char *bytes = data;

    for (size_t i = 0; i < size; i += PER_LINE) {
        size_t left = size - i;

        dump_line(first_place + i, bytes + i, left < PER_LINE ? left : PER_LINE);
    }
    printf("%08zx\n", first_place + size);
}

/* ---- reading ---- */

/* Reads the whole input. The caller must free the result.
   NULL if there is not enough memory. */
static unsigned char *read_all(size_t *size)
{
    size_t capacity = START;
    size_t used = 0;
    unsigned char *data = malloc(capacity);

    if (data == NULL) {
        return NULL;
    }
    for (;;) {
        size_t n = fread(data + used, 1, capacity - used, stdin);

        used += n;
        if (used < capacity) {
            break;    /* less than requested: the end */
        }

        unsigned char *larger = capacity > (size_t)-1 / 2 ? NULL : realloc(data, capacity * 2);

        if (larger == NULL) {
            free(data);
            return NULL;
        }
        data = larger;
        capacity *= 2;
    }
    *size = used;
    return data;
}

/* ---- options ---- */

static bool parse_size(const char *text, size_t *result)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE || n < 0 || n > 1000000000) {
        return false;
    }
    *result = (size_t)n;
    return true;
}

static bool parse_options(int argc, char *argv[], size_t *skip, size_t *limit)
{
    for (int i = 1; i < argc; i += 2) {
        size_t *target = NULL;

        if (strcmp(argv[i], "-n") == 0) {
            target = limit;
        } else if (strcmp(argv[i], "-s") == 0) {
            target = skip;
        }
        if (target == NULL || i + 1 >= argc || !parse_size(argv[i + 1], target)) {
            return false;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    size_t skip = 0;
    size_t limit = (size_t)-1;
    size_t size = 0;

    if (!parse_options(argc, argv, &skip, &limit)) {
        fprintf(stderr, "Usage: dump [-n COUNT] [-s SKIP] < file\n");
        return 1;
    }

    unsigned char *data = read_all(&size);

    if (data == NULL) {
        fprintf(stderr, "Not enough memory.\n");
        return 1;
    }
    if (skip > size) {
        skip = size;
    }

    size_t left = size - skip;

    dump(data + skip, left < limit ? left : limit, skip);
    free(data);
    return 0;
}
