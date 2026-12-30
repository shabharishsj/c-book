#include <stdio.h>

struct item {
    const char *title;
    const struct item *child;       /* the first one */
    const struct item *sibling;     /* the next one on the same level */
};

static void print_menu(const struct item *i, int level)
{
    for (; i != NULL; i = i->sibling) {
        printf("%*s%s\n", level * 4, "", i->title);
        print_menu(i->child, level + 1);
    }
}

int main(void)
{
    static const struct item high = {"high", NULL, NULL};
    static const struct item low = {"low", NULL, &high};
    static const struct item version = {"version", NULL, NULL};
    static const struct item target = {"target", &low, NULL};
    static const struct item info = {"info", &version, NULL};
    static const struct item settings = {"settings", &target, &info};

    print_menu(&settings, 0);
    return 0;
}
