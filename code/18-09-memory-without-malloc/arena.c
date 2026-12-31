#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { ARENA = 256 };

alignas(max_align_t) static unsigned char arena[ARENA];
static size_t used;

/* NULL if it does not fit. The piece fits every type. */
static void *cut(size_t size)
{
    const size_t unit = alignof(max_align_t);
    size_t rounded = (size + unit - 1) / unit * unit;

    if (size > ARENA || rounded > ARENA - used) {
        return NULL;
    }
    used += rounded;
    return arena + used - rounded;
}

int main(void)
{
    uint16_t *readings = cut(50 * sizeof *readings);
    double *factors = cut(5 * sizeof *factors);

    printf("both: %s, one more with 200: %s\n",
           readings != NULL && factors != NULL ? "yes" : "no", cut(200) != NULL ? "yes" : "no");
    return 0;
}
