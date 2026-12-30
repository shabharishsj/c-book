#include <stdbool.h>
#include <stdio.h>

enum { NODES = 4 };
enum state { NEW, OPEN, DONE };

static bool edge[NODES][NODES];
static enum state states[NODES];

static bool has_circle(int node)
{
    if (states[node] == DONE) {
        return false;
    }
    if (states[node] == OPEN) {
        return true;
    }
    states[node] = OPEN;
    for (int next = 0; next < NODES; next++) {
        if (edge[node][next] && has_circle(next)) {
            return true;
        }
    }
    states[node] = DONE;
    return false;
}

static void test(void)
{
    bool found = false;

    for (int n = 0; n < NODES; n++) {
        states[n] = NEW;
    }
    for (int n = 0; n < NODES && !found; n++) {
        found = has_circle(n);
    }
    printf("%s\n", found ? "circle" : "no circle");
}

int main(void)
{
    edge[0][1] = true;
    edge[0][2] = true;
    edge[1][3] = true;
    edge[2][3] = true;
    test();
    edge[3][0] = true;
    test();
    return 0;
}
