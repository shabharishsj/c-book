#include <stdio.h>
#include <threads.h>

struct player {
    int number;                 /* 0 or 1 */
    int rounds;
    const char *word;
};

static mtx_t lock;              /* protects turn */
static cnd_t changed;
static int turn = 0;            /* the number of the player who is next */

static int play(void *argument)
{
    const struct player *p = argument;

    for (int i = 0; i < p->rounds; i++) {
        mtx_lock(&lock);
        while (turn != p->number) {
            cnd_wait(&changed, &lock);
        }
        printf("%s\n", p->word);
        turn = 1 - turn;
        cnd_broadcast(&changed);
        mtx_unlock(&lock);
    }
    return 0;
}

int main(void)
{
    int rounds = 0;

    if (scanf("%d", &rounds) != 1 || rounds < 1 || rounds > 1000) {
        printf("1 to 1000, please\n");
        return 1;
    }

    struct player players[2] = {{0, rounds, "ping"}, {1, rounds, "pong"}};
    thrd_t threads[2];

    if (mtx_init(&lock, mtx_plain) != thrd_success
        || cnd_init(&changed) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], play, &players[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        thrd_join(threads[i], NULL);
    }
    cnd_destroy(&changed);
    mtx_destroy(&lock);
    return 0;
}
