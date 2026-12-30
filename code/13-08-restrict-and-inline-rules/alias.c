#include <stdio.h>

static void scale_plain(float *values, const float *factor, int n)
{
    for (int i = 0; i < n; i++) {
        values[i] *= *factor;
    }
}

int main(void)
{
    float v[4] = {2, 3, 4, 5};

    scale_plain(v, &v[0], 4);           /* the factor lies in the array */
    printf("%g %g %g %g\n", (double)v[0], (double)v[1], (double)v[2], (double)v[3]);
    return 0;
}
