#include <stdio.h>

struct rule {
    const char *target;
    const char *needs[4];
    int need_count;
};

static void expand(const char *recipe, const struct rule *rule)
{
    /* your code here */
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
