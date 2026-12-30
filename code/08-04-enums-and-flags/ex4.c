#include <stdbool.h>
#include <stdio.h>

enum move { MOVE_ROCK, MOVE_PAPER, MOVE_SCISSORS, MOVE_COUNT };
enum result { RESULT_DRAW, RESULT_ADA, RESULT_BOB, RESULT_COUNT };

static const char *const move_names[MOVE_COUNT] = {
    [MOVE_ROCK] = "rock", [MOVE_PAPER] = "paper", [MOVE_SCISSORS] = "scissors"
};

static const char *const result_names[RESULT_COUNT] = {
    [RESULT_DRAW] = "draw", [RESULT_ADA] = "Ada", [RESULT_BOB] = "Bob"
};

static bool parse_move(char c, enum move *move)
{
    switch (c) {
    case 'r':
        *move = MOVE_ROCK;
        return true;
    case 'p':
        *move = MOVE_PAPER;
        return true;
    case 's':
        *move = MOVE_SCISSORS;
        return true;
    default:
        return false;
    }
}

static enum result play(enum move ada, enum move bob)
{
    /* each move beats the one before it in the list */
    return (enum result)(((int)ada - (int)bob + 3) % 3);
}

int main(void)
{
    char pair[3] = "";
    int score[RESULT_COUNT] = {0};

    while (scanf("%2s", pair) == 1) {
        enum move ada = MOVE_ROCK;
        enum move bob = MOVE_ROCK;

        if (!parse_move(pair[0], &ada) || !parse_move(pair[1], &bob)) {
            printf("?\n");
            continue;
        }

        enum result result = play(ada, bob);

        printf("%s %s: %s\n", move_names[ada], move_names[bob], result_names[result]);
        score[result]++;
    }
    printf("Ada %d, Bob %d, draws %d\n",
           score[RESULT_ADA], score[RESULT_BOB], score[RESULT_DRAW]);
    return 0;
}
