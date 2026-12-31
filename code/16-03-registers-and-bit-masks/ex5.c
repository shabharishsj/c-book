#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct field {
    const char *name;                   /* NULL: reserved */
    unsigned int high;
    unsigned int low;
    uint32_t after_reset;
};

static const struct field control[] = {
    {"ON", 0, 0, 0}, {"SEND", 1, 1, 0}, {"RECEIVE", 2, 2, 0}, {NULL, 3, 3, 0},
    {"PARITY", 5, 4, 0}, {"STOP", 6, 6, 0}, {NULL, 15, 7, 0x40},
    {"DIVIDER", 27, 16, 0}, {NULL, 31, 28, 0}
};

enum { FIELDS = sizeof control / sizeof control[0] };

/* The largest number that fits into the field. */
static uint32_t largest(const struct field *f)
{
    return UINT32_MAX >> (31 - (f->high - f->low));
}

/* Every bit must belong to exactly one entry. */
static bool table_is_right(const struct field *fields, size_t count)
{
    uint32_t seen = 0;

    for (size_t i = 0; i < count; i++) {
        uint32_t mask = largest(&fields[i]) << fields[i].low;

        if ((seen & mask) != 0) {
            return false;
        }
        seen |= mask;
    }
    return seen == UINT32_MAX;
}

/* true if it is reserved and wrong. */
static bool print_field(const struct field *f, uint32_t reg)
{
    uint32_t value = reg >> f->low & largest(f);

    if (f->name != NULL) {
        printf("%s = %u\n", f->name, (unsigned)value);
        return false;
    }
    if (value == f->after_reset) {
        return false;
    }
    printf("reserved %u", f->high);
    if (f->high != f->low) {
        printf(" to %u", f->low);
    }
    printf(" = %u, should be %u\n", (unsigned)value, (unsigned)f->after_reset);
    return true;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    bool wrong = false;

    if (!table_is_right(control, FIELDS)) {
        printf("table is wrong\n");
        return 1;
    }
    errno = 0;

    unsigned long n = argc == 2 ? strtoul(argv[1], &end, 0) : 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || errno != 0 || n > UINT32_MAX) {
        fprintf(stderr, "Usage: ex5 VALUE\n");
        return 2;
    }
    for (size_t i = 0; i < FIELDS; i++) {
        wrong = print_field(&control[i], (uint32_t)n) || wrong;
    }
    if (!wrong) {
        printf("reserved: ok\n");
    }
    return 0;
}
