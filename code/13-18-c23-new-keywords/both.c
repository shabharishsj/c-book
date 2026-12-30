#include <stddef.h>
#include <stdio.h>

#if __STDC_VERSION__ <= 201710L
#include <assert.h>
#include <stdbool.h>
#define nullptr NULL
#endif

static_assert(sizeof(int) >= 4, "needs 32 bits");

static bool is_set(const int *p)
{
    return p != nullptr;
}

int main(void)
{
    int value = 3;

    printf("%d %d\n", is_set(&value), is_set(nullptr));
    return 0;
}
