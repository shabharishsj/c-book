#include <stdio.h>

struct station {
    const char *name;
    struct station *next;       /* NULL: the last one */
};

int main(void)
{
    struct station harbour = {"Harbour", NULL};
    struct station museum = {"Museum", &harbour};
    struct station airport = {"Airport", &museum};

    for (const struct station *s = &airport; s != NULL; s = s->next) {
        printf("%s%s", s->name, s->next != NULL ? " -> " : "\n");
    }

    /* a new stop between Museum and Harbour */
    struct station park = {"Park", museum.next};

    museum.next = &park;
    for (const struct station *s = &airport; s != NULL; s = s->next) {
        printf("%s%s", s->name, s->next != NULL ? " -> " : "\n");
    }
    return 0;
}
