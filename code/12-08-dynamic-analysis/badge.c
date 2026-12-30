#include <stdio.h>
#include <string.h>

struct badge {
    char name[8];
    char role[8];
};

static void badge_name(struct badge *b, const char *name)
{
    char *p = b->name;

    while (*name != '\0') {
        *p++ = *name++;
    }
    *p = '\0';
}

int main(void)
{
    struct badge b = {"", "guest"};

    badge_name(&b, "Rosalindadmin");
    printf("role: %s\n", b.role);
    return 0;
}
