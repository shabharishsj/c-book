#include <stdio.h>
#include "ex3-game-starter.h"

int main(void)
{
    game_hit();
    game_lose_life();
    printf("score %d, lives %d\n", score, lives);
    return 0;
}
