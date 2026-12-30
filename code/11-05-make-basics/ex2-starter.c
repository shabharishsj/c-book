#include <stdio.h>
#include <string.h>

#define MAX_NEEDS 8

/* Cuts line into pieces. Hands back how many prerequisites there are. */
static int split_rule(char *line, char **target, char *needs[], int max)
{
    /* your code here */
    return -1;
}

static void show(const char *text)
{
    char line[100] = "";
    char *target = NULL;
    char *needs[MAX_NEEDS] = {NULL};

    snprintf(line, sizeof line, "%s", text);

    int count = split_rule(line, &target, needs, MAX_NEEDS);

    if (count < 0) {
        printf("missing separator\n");
        return;
    }
    printf("[%s] needs %d:", target, count);
    for (int i = 0; i < count; i++) {
        printf(" [%s]", needs[i]);
    }
    printf("\n");
}

int main(void)
{
    show("trip: trip.o clock.o");
    show("clean:");
    show("all:   trip");
    show("just some words");
    return 0;
}
