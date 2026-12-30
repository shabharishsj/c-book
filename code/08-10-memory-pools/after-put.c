#include <stdio.h>
#include <string.h>

union slot {
    union slot *next;
    char text[16];
};

static union slot slots[2];
static union slot *first = NULL;

static void put(char *text)
{
    union slot *s = (union slot *)(void *)text;

    s->next = first;
    first = s;
}

int main(void)
{
    char *name = slots[0].text;

    strcpy(name, "Ada Lovelace");
    put(name);
    printf("\"%s\"\n", name);
    return 0;
}
