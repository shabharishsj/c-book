#ifndef GAME_H
#define GAME_H

static int score;
extern int lives = 3;

void game_hit(void);
void game_lose_life(void);

#endif
