#include <stdio.h>

struct rule {
    const char *target;
    const char *needs[4];
    int need_count;
};

static void print_all(const struct rule *rule)
{
    for (int i = 0; i < rule->need_count; i++) {
        printf("%s%s", i > 0 ? " " : "", rule->needs[i]);
    }
}

static void expand(const char *recipe, const struct rule *rule)
{
    for (const char *p = recipe; *p != '\0'; p++) {
        if (*p != '$') {
            putchar(*p);
            continue;
        }
        switch (p[1]) {
        case '@':
            printf("%s", rule->target);
            p++;
            break;
        case '<':
            printf("%s", rule->need_count > 0 ? rule->needs[0] : "");
            p++;
            break;
        case '^':
            print_all(rule);
            p++;
            break;
        case '$':
            putchar('$');
            p++;
            break;
        default:
            putchar('$');
            break;
        }
    }
    printf("\n");
}

int main(void)
{
    const struct rule object = {"build/main.o", {"src/main.c", "diary.h"}, 2};
    const struct rule program = {"diary", {"main.o", "diary.o"}, 2};

    expand("gcc -c $< -o $@", &object);
    expand("gcc $^ -lm -o $@", &program);
    expand("echo $$HOME costs 5$", &program);
    return 0;
}
