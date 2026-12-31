#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_PLACES 10
#define MAX_DEPTH   8

struct place {
    const char *name;
    long time;
    bool is_printed;
};

static struct place places[MAX_PLACES];
static int place_count;
static int open[MAX_DEPTH];     /* indexes in places */
static int depth;
static long last;               /* the last change */
static long now;                /* the played time */

static void work(long ticks)
{
    now += ticks;
}

/* The time since the last change belongs to the innermost open place. */
static void account(void)
{
    if (depth > 0) {
        places[open[depth - 1]].time += now - last;
    }
    last = now;
}

static int find_or_add(const char *name)
{
    for (int i = 0; i < place_count; i++) {
        if (strcmp(places[i].name, name) == 0) {
            return i;
        }
    }
    assert(place_count < MAX_PLACES);
    places[place_count] = (struct place){.name = name};
    place_count++;
    return place_count - 1;
}

static void profile_enter(const char *name)
{
    assert(depth < MAX_DEPTH);
    account();
    open[depth] = find_or_add(name);
    depth++;
}

static void profile_leave(void)
{
    assert(depth > 0);
    account();
    depth--;
}

static void profile_print(void)
{
    long total = 0;

    for (int i = 0; i < place_count; i++) {
        total += places[i].time;
        places[i].is_printed = false;
    }
    for (int line = 0; line < place_count; line++) {
        struct place *best = NULL;

        for (int i = 0; i < place_count; i++) {
            if (!places[i].is_printed && (best == NULL || places[i].time > best->time)) {
                best = &places[i];
            }
        }
        best->is_printed = true;
        printf("%-10s%7ld%4ld%%\n", best->name, best->time,
               total > 0 ? best->time * 100 / total : 0);
    }
}

int main(void)
{
    profile_enter("read");
    work(10);
    profile_leave();
    for (int i = 0; i < 3; i++) {
        profile_enter("calculate");
        work(5);
        profile_enter("root");
        work(20);
        profile_leave();
        work(5);
        profile_leave();
    }
    profile_enter("print");
    work(10);
    profile_leave();
    profile_print();
    return 0;
}
