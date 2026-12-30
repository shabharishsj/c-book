#include <stdio.h>
#include <string.h>

enum { TYPES = 6, MODELS = 4, MAX_MEMBERS = 20, WORD = 20 };

static const char *const type_names[TYPES] = {
    "char", "short", "int", "long", "longlong", "pointer"
};

struct model {
    const char *name;
    int sizes[TYPES];                   /* in the order of type_names */
};

static const struct model models[MODELS] = {
    {"IP16", {1, 2, 2, 4, 8, 2}},
    {"ILP32", {1, 2, 4, 4, 8, 4}},
    {"LLP64", {1, 2, 4, 4, 8, 8}},
    {"LP64", {1, 2, 4, 8, 8, 8}}
};

/* NULL if there is no such model. */
static const struct model *find_model(const char *name)
{
    for (int i = 0; i < MODELS; i++) {
        if (strcmp(models[i].name, name) == 0) {
            return &models[i];
        }
    }
    return NULL;
}

/* -1 if there is no such type. */
static int find_type(const char *name)
{
    for (int i = 0; i < TYPES; i++) {
        if (strcmp(type_names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static int round_up(int value, int alignment)
{
    return (value + alignment - 1) / alignment * alignment;
}

static void print_layout(const struct model *m, const int *members, int count)
{
    int offset = 0;
    int largest = 1;

    for (int i = 0; i < count; i++) {
        int size = m->sizes[members[i]];

        offset = round_up(offset, size);
        printf("%s at %d\n", type_names[members[i]], offset);
        offset += size;
        largest = size > largest ? size : largest;
    }
    printf("size %d\n", round_up(offset, largest));
}

int main(void)
{
    char word[WORD] = "";
    int members[MAX_MEMBERS] = {0};
    int count = 0;

    if (scanf("%19s", word) != 1) {
        return 1;
    }

    const struct model *m = find_model(word);

    if (m == NULL) {
        printf("unknown: %s\n", word);
        return 1;
    }
    while (count < MAX_MEMBERS && scanf("%19s", word) == 1) {
        members[count] = find_type(word);
        if (members[count] < 0) {
            printf("unknown: %s\n", word);
            return 1;
        }
        count++;
    }
    print_layout(m, members, count);
    return 0;
}
