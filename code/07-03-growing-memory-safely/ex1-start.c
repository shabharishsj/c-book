#include <stdio.h>

int main(void)
{
    size_t capacity = 0;
    int moves = 0;

    for (size_t count = 0; count < 20; count++) {
        if (count == capacity) {
            capacity = capacity == 0 ? 4 : capacity * 2;
            moves++;
        }
    }
    printf("capacity %zu, %d calls of realloc\n", capacity, moves);
    return 0;
}
