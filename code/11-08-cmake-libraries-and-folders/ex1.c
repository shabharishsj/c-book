#include <stdbool.h>
#include <stdio.h>

enum scope { SCOPE_PRIVATE, SCOPE_INTERFACE, SCOPE_PUBLIC, SCOPE_COUNT };

static bool for_myself(enum scope scope)
{
    return scope != SCOPE_INTERFACE;
}

static bool for_users(enum scope scope)
{
    return scope != SCOPE_PRIVATE;
}

int main(void)
{
    static const char *const names[SCOPE_COUNT] = {
        [SCOPE_PRIVATE] = "PRIVATE",
        [SCOPE_INTERFACE] = "INTERFACE",
        [SCOPE_PUBLIC] = "PUBLIC",
    };

    for (enum scope i = SCOPE_PRIVATE; i < SCOPE_COUNT; i++) {
        printf("%s: %s%s%s\n", names[i], for_myself(i) ? "me" : "",
               for_myself(i) && for_users(i) ? " and " : "",
               for_users(i) ? "users" : "");
    }
    return 0;
}
