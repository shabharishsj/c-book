#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct guest {
    char *name;
    int room;
};

static struct guest *guest_new(const char *name, int room)
{
    struct guest *g = malloc(sizeof *g);

    if (g == NULL) {
        return NULL;
    }
    g->room = room;
    g->name = malloc(strlen(name) + 1);
    if (g->name == NULL) {
        free(g);
        return NULL;
    }
    strcpy(g->name, name);
    return g;
}

static void guest_check_out(struct guest *g)
{
    printf("room %d is free again\n", g->room);
    free(g->name);
    free(g);
}

static void guest_say_goodbye(const struct guest *g)
{
    printf("goodbye, %s\n", g->name);
}

int main(void)
{
    struct guest *g = guest_new("Ada", 12);

    if (g == NULL) {
        return EXIT_FAILURE;
    }
    guest_check_out(g);
    guest_say_goodbye(g);
    return EXIT_SUCCESS;
}
