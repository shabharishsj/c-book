#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { CHANNELS = 4, MOST = 1000 };

struct channel {
    bool used;
    int priority;
    int every;
    int count;
    int came;                                   /* requests so far */
    bool waiting;
    int since;
    int carried;
    int lost;
    int longest;
};

static void requests(struct channel *c, int now)
{
    if (!c->used || c->came == c->count || now % c->every != 0) {
        return;
    }
    c->came++;
    if (c->waiting) {
        c->lost++;
    } else {
        c->waiting = true;
        c->since = now;
    }
}

static struct channel *most_important(struct channel *all)
{
    struct channel *best = NULL;

    for (int i = 0; i < CHANNELS; i++) {
        if (all[i].waiting && (best == NULL || all[i].priority > best->priority)) {
            best = &all[i];
        }
    }
    return best;
}

static bool finished(const struct channel *all)
{
    for (int i = 0; i < CHANNELS; i++) {
        if (all[i].used && (all[i].waiting || all[i].came < all[i].count)) {
            return false;
        }
    }
    return true;
}

static void run(struct channel *all)
{
    int now = 0;
    int busy = 0;

    while (!finished(all)) {
        struct channel *c = NULL;

        now++;
        for (int i = 0; i < CHANNELS; i++) {
            requests(&all[i], now);
        }
        c = most_important(all);
        if (c != NULL) {
            int wait = now - c->since;

            c->waiting = false;
            c->carried++;
            c->longest = wait > c->longest ? wait : c->longest;
            busy++;
        }
    }
    for (int i = 0; i < CHANNELS; i++) {
        if (all[i].used) {
            printf("channel %d: %d carried, %d lost, longest wait %d\n", i, all[i].carried,
                   all[i].lost, all[i].longest);
        }
    }
    printf("busy %d of %d cycles\n", busy, now);
}

int main(void)
{
    struct channel all[CHANNELS] = {0};
    char line[100];
    int number = 0;
    bool any = false;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct channel c = {.used = true};
        int n = 0;
        char rest[2] = "";

        number++;
        if (strcmp(line, "run\n") == 0 && any) {
            run(all);
            return 0;
        }
        if (strcmp(line, "run\n") == 0) {
            break;
        }
        if (sscanf(line, "channel %d %d %d %d %1s", &n, &c.priority, &c.every, &c.count,
                   rest) != 4
            || n < 0 || n >= CHANNELS || all[n].used || c.priority < 0 || c.priority > 3
            || c.every < 1 || c.every > MOST || c.count < 1 || c.count > MOST) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        all[n] = c;
        any = true;
    }
    fprintf(stderr, "nothing to do\n");
    return 1;
}
