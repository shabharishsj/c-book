#include <stdio.h>

int main(void)
{
    const int first[] = {1};
    const int second[] = {1, 1};
    const int third[] = {1, 2, 1};
    const int *rows[] = {first, second, third};

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c <= r; c++) {
            printf("%d ", rows[r][c]);
        }
        printf("\n");
    }
    return 0;
}
