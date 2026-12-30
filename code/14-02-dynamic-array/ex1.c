#include <stdio.h>

int main(void)
{
    int capacity = 4;
    int moves = 0;
    int copied = 0;

    for (int count = 0; count < 20; count++) {
        if (count == capacity) {
            copied += count;
            capacity *= 4;
            moves++;
        }
    }
    printf("%d moves, %d copied, capacity %d\n", moves, copied, capacity);
    return 0;
}
