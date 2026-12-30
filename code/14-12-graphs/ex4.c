#include <stdio.h>
#include <string.h>

enum { ROWS = 20, COLUMNS = 40, FIELDS = ROWS * COLUMNS, UNKNOWN = -1 };

static char map[ROWS][COLUMNS + 2];     /* with '\n' and '\0' */
static int came_from[FIELDS];
static int queue[FIELDS];

/* Fills came_from until the exit is found. */
static void search(int start, int rows, int columns)
{
    static const int steps[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    int in = 0;
    int out = 0;

    came_from[start] = start;
    queue[in++] = start;
    while (out < in) {
        int here = queue[out++];

        for (int s = 0; s < 4; s++) {
            int r = here / COLUMNS + steps[s][0];
            int c = here % COLUMNS + steps[s][1];

            if (r < 0 || r >= rows || c < 0 || c >= columns
                || map[r][c] == '#' || came_from[r * COLUMNS + c] != UNKNOWN) {
                continue;
            }
            came_from[r * COLUMNS + c] = here;
            queue[in++] = r * COLUMNS + c;
        }
    }
}

int main(void)
{
    int rows = 0;
    int start = UNKNOWN;
    int end = UNKNOWN;

    while (rows < ROWS && fgets(map[rows], sizeof map[rows], stdin) != NULL) {
        map[rows][strcspn(map[rows], "\n")] = '\0';
        for (int c = 0; map[rows][c] != '\0'; c++) {
            if (map[rows][c] == 'S') {
                start = rows * COLUMNS + c;
            } else if (map[rows][c] == 'E') {
                end = rows * COLUMNS + c;
            }
        }
        rows++;
    }
    for (int f = 0; f < FIELDS; f++) {
        came_from[f] = UNKNOWN;
    }
    if (start != UNKNOWN && end != UNKNOWN) {
        search(start, rows, (int)strlen(map[0]));
    }
    if (end == UNKNOWN || came_from[end] == UNKNOWN) {
        printf("no way\n");
        return 0;
    }

    int length = 1;

    for (int f = came_from[end]; f != start; f = came_from[f]) {
        map[f / COLUMNS][f % COLUMNS] = 'o';
        length++;
    }
    for (int r = 0; r < rows; r++) {
        printf("%s\n", map[r]);
    }
    printf("%d steps\n", length);
    return 0;
}
