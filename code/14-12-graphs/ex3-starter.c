#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { NODES = 4 };

static bool edge[NODES][NODES];
static bool visited[NODES];

static bool has_circle(int node)
{
    if (visited[node]) {
        return true;
    }
    visited[node] = true;
    for (int next = 0; next < NODES; next++) {
        if (edge[node][next] && has_circle(next)) {
            return true;
        }
    }
    return false;
}

static void test(void)
{
    bool found = false;

    memset(visited, 0, sizeof visited);
    for (int n = 0; n < NODES && !found; n++) {
        if (!visited[n]) {
            found = has_circle(n);
        }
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
