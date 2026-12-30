#include <stdbool.h>
#include <stdio.h>

enum scope { SCOPE_PRIVATE, SCOPE_PUBLIC };

static bool for_myself(enum scope scope)
{
    return scope == SCOPE_PRIVATE || scope == SCOPE_PUBLIC;
}

static bool for_users(enum scope scope)
{
    return scope == SCOPE_PUBLIC;
}

int main(void)
{
    printf("PRIVATE: %d %d\n", for_myself(SCOPE_PRIVATE),
           for_users(SCOPE_PRIVATE));
    printf("PUBLIC: %d %d\n", for_myself(SCOPE_PUBLIC),
           for_users(SCOPE_PUBLIC));
    return 0;
}
