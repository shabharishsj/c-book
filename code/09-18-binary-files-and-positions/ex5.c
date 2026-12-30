#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { ENTRIES = 1000 };

struct entry {
    char name[16];
    int32_t number;
};

_Static_assert(sizeof(struct entry) == 20, "a record must have 20 bytes");

static bool create(const char *name)
{
    FILE *file = fopen(name, "wb");

    if (file == NULL) {
        return false;
    }
    for (int i = 0; i < ENTRIES; i++) {
        struct entry e = {.number = 5000 + i};

        snprintf(e.name, sizeof e.name, "user%04d", i % 10000);
        fwrite(&e, sizeof e, 1, file);
    }

    bool ok = !ferror(file);

    return fclose(file) == 0 && ok;
}

static long record_count(FILE *file)
{
    if (fseek(file, 0, SEEK_END) != 0) {
        return -1;
    }
    return ftell(file) / (long)sizeof(struct entry);
}

/* *reads becomes the number of records that were read. */
static bool find(FILE *file, const char *name, int32_t *number, int *reads)
{
    long low = 0;
    long high = record_count(file);

    *reads = 0;
    while (low < high) {
        long middle = low + (high - low) / 2;
        struct entry e = {.number = 0};

        if (fseek(file, middle * (long)sizeof e, SEEK_SET) != 0
            || fread(&e, sizeof e, 1, file) != 1) {
            return false;
        }
        (*reads)++;

        int order = strncmp(name, e.name, sizeof e.name);

        if (order == 0) {
            *number = e.number;
            return true;
        }
        if (order < 0) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return false;
}

int main(void)
{
    const char *names[] = {"user0500", "user0000", "user0999", "nobody"};
    const char *file_name = "phone.tmp";
    bool fast = true;

    if (!create(file_name)) {
        perror(file_name);
        return 1;
    }

    FILE *file = fopen(file_name, "rb");

    if (file == NULL) {
        perror(file_name);
        return 1;
    }
    for (int i = 0; i < 4; i++) {
        int32_t number = 0;
        int reads = 0;

        if (find(file, names[i], &number, &reads)) {
            printf("%s: %d\n", names[i], (int)number);
        } else {
            printf("%s: not found\n", names[i]);
        }
        fast = fast && reads <= 10;
    }
    printf("at most 10 reads per search: %s\n", fast ? "yes" : "no");
    fclose(file);
    remove(file_name);
    return 0;
}
