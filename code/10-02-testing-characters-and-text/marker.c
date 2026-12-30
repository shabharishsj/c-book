#include <stdio.h>

enum { NO_CHARACTER = -1 };

int main(void)
{
    const char data[] = {'a', 'b', '\xFF', 'c', 'd'};
    int count = 0;

    for (int i = 0; i < 5; i++) {
        int c = data[i];

        if (c == NO_CHARACTER) {
            continue;
        }
        count++;
    }
    printf("%d of 5 characters were counted\n", count);
    return 0;
}
