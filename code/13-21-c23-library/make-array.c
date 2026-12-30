#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>

/* nullptr if there is not enough memory, or if the size does not fit */
[[nodiscard]] static double *make_table(size_t rows, size_t columns)
{
    size_t count = 0;
    size_t bytes = 0;

    if (ckd_mul(&count, rows, columns) || ckd_mul(&bytes, count, sizeof(double))) {
        return nullptr;
    }
    return malloc(bytes);
}

int main(void)
{
    double *good = make_table(100, 20);
    double *bad = make_table(5'000'000'000, 5'000'000'000);

    printf("%s\n", good != nullptr ? "made" : "refused");
    printf("%s\n", bad != nullptr ? "made" : "refused");
    free(good);
    free(bad);
    return 0;
}
