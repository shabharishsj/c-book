#include "ex3-game-starter.h"

void game_hit(void)
{
    score += 10;
}

static void game_lose_life(void)
{
    lives--;
}
