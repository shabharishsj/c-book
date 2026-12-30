#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { N = 1000, BLOCK = 16 };

static int from[N][N];
static int to_simple[N][N];
static int to_blocks[N][N];

void transpose_simple(int to[N][N])
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[c][r] = from[r][c];
        }
    }
}

void transpose_blocks(int to[N][N])
{
    for (int r0 = 0; r0 < N; r0 += BLOCK) {
        for (int c0 = 0; c0 < N; c0 += BLOCK) {
            for (int r = r0; r < r0 + BLOCK && r < N; r++) {
                for (int c = c0; c < c0 + BLOCK && c < N; c++) {
                    to[c][r] = from[r][c];
                }
            }
        }
    }
}

int main(void)
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            from[r][c] = r * N + c;
        }
    }
    transpose_simple(to_simple);
    transpose_blocks(to_blocks);
    assert(to_simple[7][3] == 3007);
    assert(memcmp(to_simple, to_blocks, sizeof to_simple) == 0);
    printf("Both are equal.\n");
    return 0;
}
