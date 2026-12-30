#include <stdio.h>
#include <stdlib.h>

static int *load(int count)
{
    int *bytes = malloc((size_t)count * sizeof *bytes);

    if (bytes == NULL) {
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < count; i++) {
        bytes[i] = 800000000 + i * 50000000;
    }
    return bytes;
}

int main(void)
{
    const int days = 5;
    int *bytes = load(days);
    long long total = 0;
    int busiest = 0;

    for (int i = 0; i < days; i++) {
        total += bytes[i];
    }
    for (int i = 1; i < days; i++) {
        if (bytes[i] > bytes[busiest]) {
            busiest = i;
        }
    }
    free(bytes);
    printf("total %lld bytes\n", total);
    printf("busiest day: %d\n", busiest + 1);
    return 0;
}
