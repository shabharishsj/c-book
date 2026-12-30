#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char *name;    /* owned by the list */
    int age;
};

struct people {
    struct person *items;
    size_t count;
    size_t capacity;
};

void people_free(struct people *list)
{
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i].name);
    }
    free(list->items);
    *list = (struct people){0};
}

bool people_add(struct people *list, const char *name, int age)
{
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 4 : list->capacity * 2;

        if (capacity > SIZE_MAX / sizeof *list->items) {
            return false;
        }

        struct person *larger = realloc(list->items, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        list->items = larger;
        list->capacity = capacity;
    }

    char *copy = malloc(strlen(name) + 1);

    if (copy == NULL) {
        return false;
    }
    strcpy(copy, name);
    list->items[list->count] = (struct person){.name = copy, .age = age};
    list->count++;
    return true;
}

/* to must be empty. In case of failure, it is empty again afterwards. */
bool people_copy(struct people *to, const struct people *from)
{
    for (size_t i = 0; i < from->count; i++) {
        if (!people_add(to, from->items[i].name, from->items[i].age)) {
            people_free(to);
            return false;
        }
    }
    return true;
}

static void sort_by_age(struct people *list)
{
    for (size_t i = 1; i < list->count; i++) {
        struct person p = list->items[i];
        size_t k = i;

        while (k > 0 && list->items[k - 1].age > p.age) {
            list->items[k] = list->items[k - 1];
            k--;
        }
        list->items[k] = p;
    }
}

static void show(const char *title, const struct people *list)
{
    printf("%-9s", title);
    for (size_t i = 0; i < list->count; i++) {
        printf("%s %s %d", i > 0 ? "," : "", list->items[i].name, list->items[i].age);
    }
    printf("\n");
}

int main(void)
{
    struct people original = {0};
    struct people copy = {0};
    bool ok = people_add(&original, "Ada", 36)
              && people_add(&original, "Bob", 12)
              && people_add(&original, "Mia", 70)
              && people_copy(&copy, &original);

    if (ok) {
        copy.items[0].name[0] = 'I';
        sort_by_age(&copy);
        show("original:", &original);
        show("copy:", &copy);
    }
    people_free(&copy);
    people_free(&original);
    return ok ? 0 : 1;
}
