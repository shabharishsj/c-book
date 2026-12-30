#include <stdbool.h>
#include <stdio.h>

enum { STATIONS = 7, NOBODY = -1 };

static const char *const names[STATIONS] = {
    "Zoo", "Castle", "Park", "Harbour", "Market", "Airport", "Island",
};

static bool connected[STATIONS][STATIONS];

static void connect(int a, int b)
{
    connected[a][b] = true;
    connected[b][a] = true;
}

/* Fills came_from: the station before each one on a shortest way, or NOBODY. */
static void search_from(int start, int came_from[STATIONS], bool visited[STATIONS])
{
    int queue[STATIONS];                /* each station is put in at most once */
    int in = 0;
    int out = 0;

    for (int s = 0; s < STATIONS; s++) {
        visited[s] = false;
        came_from[s] = NOBODY;
    }
    visited[start] = true;
    queue[in++] = start;
    while (out < in) {
        int here = queue[out++];

        for (int next = 0; next < STATIONS; next++) {
            if (connected[here][next] && !visited[next]) {
                visited[next] = true;
                came_from[next] = here;
                queue[in++] = next;
            }
        }
    }
}

/* Prints the way in the right direction. Returns the number of stations on it. */
static int print_way(const int came_from[STATIONS], int to)
{
    int before = 0;

    if (came_from[to] != NOBODY) {
        before = print_way(came_from, came_from[to]);
        printf(" - ");
    }
    printf("%s", names[to]);
    return before + 1;
}

int main(void)
{
    int came_from[STATIONS];
    bool visited[STATIONS];

    connect(0, 1);
    connect(0, 2);
    connect(1, 3);
    connect(2, 4);
    connect(4, 3);
    connect(3, 5);
    search_from(0, came_from, visited);
    for (int s = 3; s < STATIONS; s++) {
        if (visited[s]) {
            int stations = print_way(came_from, s);

            printf(" (%d stops)\n", stations - 1);
        } else {
            printf("no way to %s\n", names[s]);
        }
    }
    return 0;
}
