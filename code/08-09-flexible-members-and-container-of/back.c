#include <stddef.h>
#include <stdio.h>

struct link {
    struct link *next;
};

struct person {
    const char *name;
    int age;
    struct link link;
};

static struct person *person_of(struct link *l)
{
    return (struct person *)((char *)l - offsetof(struct person, link));
}

int main(void)
{
    struct person ada = {.name = "Ada", .age = 36};
    struct link *hook = &ada.link;

    printf("the hook is %zu bytes behind the beginning\n", offsetof(struct person, link));
    printf("%s, %d\n", person_of(hook)->name, person_of(hook)->age);
    return 0;
}
