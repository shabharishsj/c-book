#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[100];
    long before = 0;
    long after = 0;
    int full = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char name[17] = "";
        char rest[2] = "";
        long words = 0;
        long left = 0;

        if (sscanf(line, "%16s %ld %ld %1s", name, &words, &left, rest) != 3 || strlen(name) > 15
            || words < 1 || words > 100000 || left < 0 || left > words) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        long used = words - left;
        long size = ((used + 16) * 5 + 3) / 4;

        size = (size + 7) / 8 * 8;
        before += words;
        if (left == 0) {
            printf("%s: used %ld, FULL\n", name, used);
            after += words;
            full++;
        } else {
            printf("%s: used %ld, %ld -> %ld\n", name, used, words, size);
            after += size;
        }
    }
    printf("total %ld -> %ld\n", before, after);
    return full > 0;
}
