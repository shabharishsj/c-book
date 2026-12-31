#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 50, LARGEST = 1000000 };
enum operation { LOAD, ADD, STORE, LOCK, UNLOCK };

struct instruction {
    enum operation operation;
    long number;
};

struct program {
    struct instruction list[MOST];
    int count;
};

/* The words behind "main" or "handler". */
static bool parse(const char *text, struct instruction *i)
{
    char word[10] = "";
    char rest[2] = "";
    int parts = sscanf(text, "%9s %ld %1s", word, &i->number, rest);

    if (parts == 2 && strcmp(word, "add") == 0) {
        i->operation = ADD;
        return labs(i->number) <= LARGEST;
    }
    if (parts != 1) {
        return false;
    }
    if (strcmp(word, "load") == 0) {
        i->operation = LOAD;
    } else if (strcmp(word, "store") == 0) {
        i->operation = STORE;
    } else if (strcmp(word, "lock") == 0) {
        i->operation = LOCK;
    } else if (strcmp(word, "unlock") == 0) {
        i->operation = UNLOCK;
    } else {
        return false;
    }
    /* "load x" also gives 1 part, but there is something behind it */
    return sscanf(text, "%*s %1s", rest) != 1;
}

static void execute(const struct instruction *i, long *n, long *reg)
{
    if (i->operation == LOAD) {
        *reg = *n;
    } else if (i->operation == ADD) {
        *reg += i->number;
    } else if (i->operation == STORE) {
        *n = *reg;
    }
}

static void run_handler(const struct program *p, long *n)
{
    long reg = 0;

    for (int i = 0; i < p->count; i++) {
        execute(&p->list[i], n, &reg);
    }
}

/* The interrupt comes when main has executed so many instructions. */
static long attempt(const struct program *m, const struct program *h, long n, int place)
{
    long reg = 0;
    bool locked = false;
    bool pending = false;

    for (int i = 0; i <= m->count; i++) {
        if (i == place) {
            pending = true;
        }
        if (pending && (!locked || i == m->count)) {
            run_handler(h, &n);
            pending = false;
        }
        if (i < m->count) {
            execute(&m->list[i], &n, &reg);
            if (m->list[i].operation == LOCK) {
                locked = true;
            } else if (m->list[i].operation == UNLOCK) {
                locked = false;
            }
        }
    }
    return n;
}

int main(int argc, char *argv[])
{
    static struct program m;
    static struct program h;
    long results[MOST + 1];
    char *end = NULL;
    long start = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int number = 0;
    int different = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || labs(start) > LARGEST) {
        fprintf(stderr, "Usage: ex5 START\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        bool is_main = strncmp(line, "main ", 5) == 0;
        bool is_handler = strncmp(line, "handler ", 8) == 0;
        struct program *p = is_main ? &m : &h;
        struct instruction i = {0};

        number++;
        if ((!is_main && !is_handler) || p->count == MOST
            || !parse(line + (is_main ? 5 : 8), &i)
            || (is_handler && (i.operation == LOCK || i.operation == UNLOCK))) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        p->list[p->count] = i;
        p->count++;
    }
    for (int place = 0; place <= m.count; place++) {
        bool known = false;

        results[place] = attempt(&m, &h, start, place);
        printf("place %d: %ld\n", place, results[place]);
        for (int i = 0; i < place; i++) {
            known = known || results[i] == results[place];
        }
        different += !known;
    }
    if (different == 1) {
        printf("always %ld\n", results[0]);
        return 0;
    }
    printf("%d different results\n", different);
    return 1;
}
