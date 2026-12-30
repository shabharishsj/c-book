#include <stdio.h>

void move_tower(int discs, char from, char to, char spare)
{
    if (discs == 0) {
        return;
    }
    move_tower(discs - 1, from, spare, to);
    printf("disc %d: %c -> %c\n", discs, from, to);
    move_tower(discs - 1, spare, to, from);
}

int main(void)
{
    move_tower(3, 'A', 'C', 'B');
    return 0;
}
