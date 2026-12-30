#include <stdio.h>

void swap_any(void *a, void *b, size_t size)
{
    unsigned char *x = a;
    unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        unsigned char kept = x[i];

        x[i] = y[i];
        y[i] = kept;
    }
}

void sort_any(void *data, size_t count, size_t size,
              int (*compare)(const void *, const void *))
{
    unsigned char *p = data;

    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (compare(p + k * size, p + first * size) < 0) {
                first = k;
            }
        }
        if (first != i) {
            swap_any(p + i * size, p + first * size, size);
        }
    }
}

int compare_doubles(const void *a, const void *b)
{
    const double *x = a;
    const double *y = b;

    return (*x > *y) - (*x < *y);
}

int compare_texts(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;
    const char *s = *x;
    const char *t = *y;

    while (*s != '\0' && *s == *t) {
        s++;
        t++;
    }
    return (unsigned char)*s - (unsigned char)*t;
}

int main(void)
{
    double numbers[] = {2.5, -1.0, 9.75, 0.0};
    const char *fruit[] = {"pear", "fig", "apple"};

    sort_any(numbers, 4, sizeof numbers[0], compare_doubles);
    sort_any(fruit, 3, sizeof fruit[0], compare_texts);

    for (int i = 0; i < 4; i++) {
        printf("%.2f ", numbers[i]);
    }
    printf("\n");
    for (int i = 0; i < 3; i++) {
        printf("%s ", fruit[i]);
    }
    printf("\n");
    return 0;
}
