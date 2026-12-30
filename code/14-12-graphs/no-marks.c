#include <stdio.h>

static const int neighbours[3][3] = {{1, -1}, {0, 2, -1}, {1, -1}};
static int calls = 0;

static void visit(int node)
{
    calls++;
    for (int i = 0; neighbours[node][i] >= 0 && calls < 5000; i++) {
        visit(neighbours[node][i]);     /* BROKEN - do not copy */
    }
}

int main(void)
{
    visit(0);
    printf("%d visits\n", calls);
    return 0;
}
