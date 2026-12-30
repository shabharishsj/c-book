#include "ex3-game.h"

int score = 0;
int lives = 3;

void game_hit(void)
{
    score += 10;
}

void game_lose_life(void)
{
    lives--;
}
