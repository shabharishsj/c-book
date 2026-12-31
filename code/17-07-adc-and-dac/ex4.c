#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 15, LARGEST = 65535 };

static int by_value(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

static int average(const int *v, int n)
{
    int sum = 0;

    for (int i = 0; i < n; i++) {
        sum += v[i];
    }
    return (sum + n / 2) / n;
}

static int median(const int *v, int n)
{
    int copy[MOST];

    memcpy(copy, v, (size_t)n * sizeof copy[0]);
    qsort(copy, (size_t)n, sizeof copy[0], by_value);
    return copy[(n - 1) / 2];
}

int main(int argc, char *argv[])
{
    int values[MOST] = {0};
    char line[50];
    char *end = NULL;
    long n = argc == 3 ? strtol(argv[2], &end, 10) : 0;
    bool use_median = argc == 3 && strcmp(argv[1], "median") == 0;
    int count = 0;
    int before = 0;
    int largest = 0;

    if (argc != 3 || (!use_median && strcmp(argv[1], "average") != 0) || end == argv[2]
        || *end != '\0' || n < 1 || n > MOST || (use_median && n % 2 == 0)) {
        fprintf(stderr, "Usage: ex4 average|median N\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        int raw = 0;
        char rest[2] = "";

        if (sscanf(line, "%d %1s", &raw, rest) != 1 || raw < 0 || raw > LARGEST) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        values[count % n] = raw;
        count++;

        int used = count < n ? count : (int)n;
        int result = use_median ? median(values, used) : average(values, used);

        printf("%d\n", result);
        if (count > 1 && abs(result - before) > largest) {
            largest = abs(result - before);
        }
        before = result;
    }
    printf("largest jump %d\n", largest);
    return 0;
}
