#include <stdio.h>
#include <string.h>

struct version {
    const char *lines[10];
    int count;
};

static void show_change(const struct version *old, const struct version *new_one)
{
    /* your code here */
}

int main(void)
{
    const struct version a = {{"int main(void)", "{", "puts(\"Hi\");", "}"}, 4};
    const struct version b = {
        {"int main(void)", "{", "puts(\"Hello\");", "puts(\"Bye\");", "}"}, 5};
    const struct version c = {{"x", "x"}, 2};
    const struct version d = {{"x", "x", "x"}, 3};

    show_change(&a, &b);
    printf("==\n");
    show_change(&a, &a);
    printf("==\n");
    show_change(&c, &d);
    return 0;
}
