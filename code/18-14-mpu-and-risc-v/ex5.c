#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SMALLEST = 32, REGIONS = 8 };

static bool parse(const char *word, unsigned long long *value)
{
    char rest[2] = "";
    unsigned int n = 0;
    bool ok = strncmp(word, "0x", 2) == 0 && strlen(word) <= 10
              && sscanf(word + 2, "%8x%1s", &n, rest) == 1;

    *value = n;
    return ok && n % SMALLEST == 0;
}

int main(int argc, char *argv[])
{
    unsigned long long begin = 0;
    unsigned long long end = 0;
    int count = 0;

    if (argc != 3 || !parse(argv[1], &begin) || !parse(argv[2], &end) || begin >= end) {
        fprintf(stderr, "Usage: ex5 BEGIN END\n");
        return 2;
    }
    while (begin < end) {
        unsigned long long size = SMALLEST;

        while (begin % (2 * size) == 0 && 2 * size <= end - begin) {
            size *= 2;
        }
        count++;
        if (count <= REGIONS) {
            printf("0x%08llx %llu\n", begin, size);
        }
        begin += size;
    }
    if (count > REGIONS) {
        printf("too many: %d\n", count);
        return 1;
    }
    printf("%d regions\n", count);
    return 0;
}
