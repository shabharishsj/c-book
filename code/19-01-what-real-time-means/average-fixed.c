#include <stdio.h>

enum { RUNS = 100, DEADLINE = 10 };

int main(void)
{
    int worst = 0;

    for (int i = 0; i < RUNS; i++) {
        int response = i == 70 ? 60 : 2;

        worst = response > worst ? response : worst;
    }
    printf("worst %d ms: %s\n", worst, worst <= DEADLINE ? "ok" : "LATE");
    return 0;
}
