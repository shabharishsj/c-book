#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { N = 60 };

static double a[N][N];
static double b[N][N];
static double slow[N][N];
static double fast[N][N];

int main(void)
{
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            a[i][j] = i + j;
            b[i][j] = i - j;
        }
    }
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            for (int k = 0; k < N; k++) {
                slow[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < N; k++) {
            for (int j = 0; j < N; j++) {
                fast[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    assert(memcmp(slow, fast, sizeof slow) == 0);
    printf("The results are equal.\n");
    return 0;
}
