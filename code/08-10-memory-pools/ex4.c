#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 5 };

struct patient {
    struct patient *next;       /* in the free list or in the queue */
    char name[16];
};

static struct patient places[PLACES];
static struct patient *first_free;
static struct patient *head;
static struct patient *tail;

static void put(struct patient *p)
{
    p->next = first_free;
    first_free = p;
}

static struct patient *get(void)
{
    struct patient *p = first_free;

    if (p != NULL) {
        first_free = p->next;
    }
    return p;
}

static void arrive(const char *name)
{
    struct patient *p = get();

    if (p == NULL) {
        printf("full, sorry %s\n", name);
        return;
    }
    strcpy(p->name, name);
    p->next = NULL;
    if (tail == NULL) {
        head = p;
    } else {
        tail->next = p;
    }
    tail = p;
}

static void call_next(void)
{
    struct patient *p = head;

    if (p == NULL) {
        printf("nobody waiting\n");
        return;
    }
    head = p->next;
    if (head == NULL) {
        tail = NULL;
    }
    printf("%s, please\n", p->name);
    put(p);
}

int main(void)
{
    char what = ' ';
    char name[16] = "";
    int waiting = 0;

    for (int i = 0; i < PLACES; i++) {
        put(&places[i]);
    }
    while (scanf(" %c", &what) == 1) {
        if (what == '-') {
            call_next();
        } else if (what == '+' && scanf("%15s", name) == 1) {
            arrive(name);
        }
    }
    for (const struct patient *p = head; p != NULL; p = p->next) {
        waiting++;
    }
    printf("%d waiting\n", waiting);
    return 0;
}
