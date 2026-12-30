#include <stdio.h>

static const int neighbours[6][4] = {
    {1, 2, -1}, {0, 3, -1}, {0, 4, 5, -1}, {1, -1}, {2, -1}, {2, -1},
};

int main(void)
{
    int waiting[6] = {0};
    int visited[6] = {1};
    int in = 1;
    int out = 0;

    while (out < in) {
        int here = waiting[out++];

        printf("%d ", here);
        for (int i = 0; neighbours[here][i] >= 0; i++) {
            int next = neighbours[here][i];

            if (!visited[next]) {
                visited[next] = 1;
                waiting[in++] = next;
            }
        }
    }
    printf("\n");
    return 0;
}
