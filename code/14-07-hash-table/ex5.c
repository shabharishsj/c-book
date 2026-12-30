#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 16, LENGTH = 11 };

enum state { EMPTY, USED, GONE };

struct place {
    enum state state;
    char name[LENGTH];
    char number[LENGTH];
};

static struct place book[PLACES];

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

/* The place of the name, or -1. *room is the first place for a new entry, or -1. */
static int find(const char *name, int *room)
{
    uint32_t hash = hash_text(name);

    *room = -1;
    for (uint32_t i = 0; i < PLACES; i++) {
        int here = (int)((hash + i) % PLACES);

        if (book[here].state == USED) {
            if (strcmp(book[here].name, name) == 0) {
                return here;
            }
            continue;
        }
        if (*room < 0) {
            *room = here;
        }
        if (book[here].state == EMPTY) {
            break;
        }
    }
    return -1;
}

int main(void)
{
    char command[4] = "";
    char name[LENGTH] = "";
    char number[LENGTH] = "";

    while (scanf("%3s %10s", command, name) == 2) {
        int room = -1;
        int here = find(name, &room);

        if (strcmp(command, "set") == 0) {
            if (scanf("%10s", number) != 1) {
                break;
            }
            if (here < 0) {
                here = room;
            }
            if (here < 0) {
                printf("full\n");
                continue;
            }
            book[here].state = USED;
            strcpy(book[here].name, name);
            strcpy(book[here].number, number);
        } else if (here < 0) {
            printf("unknown\n");
        } else if (strcmp(command, "get") == 0) {
            printf("%s\n", book[here].number);
        } else if (strcmp(command, "del") == 0) {
            book[here].state = GONE;
        }
    }
    return 0;
}
