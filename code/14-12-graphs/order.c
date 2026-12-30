#include <stdbool.h>
#include <stdio.h>

enum { TARGETS = 5 };
enum state { NEW, OPEN, DONE };

static const char *const names[TARGETS] = {"app", "log", "control", "data", "tests"};

/* needs[a][b]: a needs b */
static bool needs[TARGETS][TARGETS] = {
    [0] = {[1] = true, [2] = true, [3] = true},     /* app: log, control, data */
    [3] = {[2] = true},                             /* data: control */
    [4] = {[3] = true},                             /* tests: data */
};

static enum state states[TARGETS];

/* Builds everything that t needs, and then t. false if there is a circle. */
static bool build(int t)
{
    if (states[t] == DONE) {
        return true;
    }
    if (states[t] == OPEN) {
        printf("circle at %s", names[t]);
        return false;
    }
    states[t] = OPEN;
    for (int other = 0; other < TARGETS; other++) {
        if (needs[t][other] && !build(other)) {
            printf(" <- %s", names[t]);
            return false;
        }
    }
    states[t] = DONE;
    printf("%s ", names[t]);
    return true;
}

static void build_all(void)
{
    for (int t = 0; t < TARGETS; t++) {
        states[t] = NEW;
    }
    for (int t = 0; t < TARGETS; t++) {
        if (!build(t)) {
            break;
        }
    }
    printf("\n");
}

int main(void)
{
    build_all();
    needs[2][0] = true;                 /* control suddenly needs app */
    build_all();
    return 0;
}
