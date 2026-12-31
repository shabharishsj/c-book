#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { REGIONS = 8, WORD = 12 };

struct region {
    unsigned int begin;
    unsigned int size;
    char privileged[WORD];
    char user[WORD];
};

static bool parse_address(const char *word, unsigned int *address)
{
    char rest[2] = "";

    return strncmp(word, "0x", 2) == 0 && strlen(word) <= 10
           && sscanf(word + 2, "%8x%1s", address, rest) == 1;
}

static bool is_permission(const char *word)
{
    static const char *const words[] = {"none", "r", "rw", "rx", "rwx"};

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (strcmp(word, words[i]) == 0) {
            return true;
        }
    }
    return false;
}

static bool parse_region(const char *line, struct region *r)
{
    char begin[WORD] = "";
    char rest[2] = "";

    return sscanf(line, "region %11s %u %11s %11s %1s", begin, &r->size, r->privileged, r->user,
                  rest) == 4
           && parse_address(begin, &r->begin) && r->size >= 32 && r->size <= 1u << 30
           && (r->size & (r->size - 1)) == 0 && r->begin % r->size == 0
           && is_permission(r->privileged) && is_permission(r->user);
}

/* The number of the region that decides, or -1. */
static int find(const struct region *regions, int count, unsigned int address)
{
    for (int i = count - 1; i >= 0; i--) {
        if (address - regions[i].begin < regions[i].size) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    struct region regions[REGIONS];
    char line[120];
    int count = 0;
    int number = 0;
    int faults = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct region r = {0};
        char who[WORD] = "";
        char what[WORD] = "";
        char word[WORD] = "";
        char rest[2] = "";
        unsigned int address = 0;

        number++;
        if (count < REGIONS && parse_region(line, &r)) {
            regions[count] = r;
            count++;
            continue;
        }

        bool ok = sscanf(line, "access %11s %11s %11s %1s", who, what, word, rest) == 3
                  && parse_address(word, &address) && strlen(what) == 1
                  && strchr("rwx", what[0]) != NULL;
        bool user = strcmp(who, "user") == 0;

        if (!ok || (!user && strcmp(who, "privileged") != 0)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int i = find(regions, count, address);
        bool allowed = !user;

        if (i != -1) {
            const char *permission = user ? regions[i].user : regions[i].privileged;

            allowed = strchr(permission, what[0]) != NULL;
        }
        printf("%s %s %s: ", who, what, word);
        if (allowed) {
            printf("ok\n");
        } else if (i == -1) {
            printf("FAULT (no region)\n");
            faults++;
        } else {
            printf("FAULT (region %d)\n", i);
            faults++;
        }
    }
    printf("%d faults\n", faults);
    return faults > 0;
}
