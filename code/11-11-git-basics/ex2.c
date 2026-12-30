#include <stdio.h>
#include <string.h>

struct version {
    const char *lines[10];
    int count;
};

static void show_change(const struct version *old, const struct version *new_one)
{
    int shorter = old->count < new_one->count ? old->count : new_one->count;
    int front = 0;
    int back = 0;

    while (front < shorter
           && strcmp(old->lines[front], new_one->lines[front]) == 0) {
        front++;
    }
    while (back < shorter - front
           && strcmp(old->lines[old->count - 1 - back],
                     new_one->lines[new_one->count - 1 - back]) == 0) {
        back++;
    }
    for (int i = front; i < old->count - back; i++) {
        printf("-%s\n", old->lines[i]);
    }
    for (int i = front; i < new_one->count - back; i++) {
        printf("+%s\n", new_one->lines[i]);
    }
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
