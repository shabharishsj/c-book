#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX_STEPS = 5, NAMES = 4 };

static const char names[NAMES + 1] = "xyab";

struct step {
    int target;                 /* which of the four is changed */
    int source;                 /* which one is read, or -1 for a digit */
    int digit;
};

struct thread {
    struct step steps[MAX_STEPS];
    int count;
};

struct state {
    int values[NAMES];
};

static bool possible[10][10];

static int find_name(char c)
{
    const char *place = c == '\0' ? NULL : strchr(names, c);

    return place == NULL ? -1 : (int)(place - names);
}

static bool read_thread(struct thread *t)
{
    char line[100] = "";

    if (fgets(line, sizeof line, stdin) == NULL) {
        return false;
    }
    for (char *word = strtok(line, " \n"); word != NULL && t->count < MAX_STEPS;
         word = strtok(NULL, " \n")) {
        struct step s = {0};

        if (strlen(word) != 3 || word[1] != '=' || find_name(word[0]) < 0) {
            return false;
        }
        s.target = find_name(word[0]);
        s.source = find_name(word[2]);
        s.digit = word[2] - '0';
        if (s.source < 0 && (s.digit < 0 || s.digit > 9)) {
            return false;
        }
        t->steps[t->count] = s;
        t->count++;
    }
    return true;
}

static struct state after(struct state now, const struct step *s)
{
    now.values[s->target] = s->source < 0 ? s->digit : now.values[s->source];
    return now;
}

/* done1 and done2: so many steps have already been carried out. */
static void explore(const struct thread *t1, int done1, const struct thread *t2,
                    int done2, struct state now)
{
    if (done1 == t1->count && done2 == t2->count) {
        possible[now.values[2]][now.values[3]] = true;
        return;
    }
    if (done1 < t1->count) {
        explore(t1, done1 + 1, t2, done2, after(now, &t1->steps[done1]));
    }
    if (done2 < t2->count) {
        explore(t1, done1, t2, done2 + 1, after(now, &t2->steps[done2]));
    }
}

int main(void)
{
    struct thread t1 = {.count = 0};
    struct thread t2 = {.count = 0};

    if (!read_thread(&t1) || !read_thread(&t2)) {
        printf("cannot read this\n");
        return 1;
    }
    explore(&t1, 0, &t2, 0, (struct state){{0}});
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            if (possible[a][b]) {
                printf("a=%d b=%d\n", a, b);
            }
        }
    }
    return 0;
}
