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

void reverse_any(void *data, size_t count, size_t size)
{
    unsigned char *p = data;

    for (size_t i = 0; i < count / 2; i++) {
        swap_any(p + i * size, p + (count - 1 - i) * size, size);
    }
}

int main(void)
{
    int whole[] = {1, 2, 3, 4, 5};
    double decimal[] = {1.5, 2.5, 3.5, 4.5};
    const char *texts[] = {"one", "two", "three"};

    reverse_any(whole, 5, sizeof whole[0]);
    reverse_any(decimal, 4, sizeof decimal[0]);
    reverse_any(texts, 3, sizeof texts[0]);

    for (int i = 0; i < 5; i++) {
        printf("%d ", whole[i]);
    }
    printf("\n");
    for (int i = 0; i < 4; i++) {
        printf("%.1f ", decimal[i]);
    }
    printf("\n");
    for (int i = 0; i < 3; i++) {
        printf("%s ", texts[i]);
    }
    printf("\n");
    return 0;
}
