#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char *name;    /* owned */
    int age;
};

void person_free(struct person *p)
{
    if (p != NULL) {
        free(p->name);
        free(p);
    }
}

/* The caller must give the result to person_free. NULL if there is no memory. */
struct person *person_new(const char *name, int age)
{
    struct person *p = calloc(1, sizeof *p);

    if (p == NULL) {
        return NULL;
    }
    p->name = malloc(strlen(name) + 1);
    if (p->name == NULL) {
        person_free(p);
        return NULL;
    }
    strcpy(p->name, name);
    p->age = age;
    return p;
}

int main(void)
{
    struct person *ada = person_new("Ada", 36);

    if (ada == NULL) {
        return 1;
    }
    printf("%s is %d\n", ada->name, ada->age);
    person_free(ada);
    return 0;
}
