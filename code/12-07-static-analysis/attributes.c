#include <stdio.h>
#include <stdlib.h>

/* The result must be handed back with give_back, and must not be ignored. */
void give_back(int *p);

__attribute__((malloc(give_back, 1), warn_unused_result))
static int *borrow(void)
{
    return malloc(sizeof(int));
}

/* p must never be NULL. */
__attribute__((nonnull(1)))
void give_back(int *p)
{
    free(p);
}

int main(void)
{
    int *p = borrow();

    if (p == NULL) {
        return EXIT_FAILURE;
    }
    *p = 7;
    printf("%d\n", *p);
    give_back(p);
    return EXIT_SUCCESS;
}
