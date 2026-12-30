#include <stddef.h>
#include <stdio.h>

#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

/* ---- a list that knows nothing about its contents ---- */

struct link {
    struct link *next;
};

static void list_push(struct link **first, struct link *l)
{
    l->next = *first;
    *first = l;
}

static size_t list_count(const struct link *first)
{
    size_t count = 0;

    for (; first != NULL; first = first->next) {
        count++;
    }
    return count;
}

/* ---- two types that can hang in it ---- */

struct person {
    const char *name;
    struct link link;
};

struct room {
    struct link link;
    int number;
};

int main(void)
{
    struct person ada = {.name = "Ada"};
    struct person bob = {.name = "Bob"};
    struct room cellar = {.number = 7};
    struct link *people = NULL;
    struct link *rooms = NULL;

    list_push(&people, &ada.link);
    list_push(&people, &bob.link);
    list_push(&rooms, &cellar.link);

    for (struct link *l = people; l != NULL; l = l->next) {
        printf("%s\n", container_of(l, struct person, link)->name);
    }
    printf("room %d\n", container_of(rooms, struct room, link)->number);
    printf("%zu people, %zu room\n", list_count(people), list_count(rooms));
    return 0;
}
