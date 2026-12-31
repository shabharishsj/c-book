#include <stdbool.h>
#include <stdio.h>

enum { LOST = 2, QUICK = 50, FAR = 5, MOST = 100, LARGEST = 1000000000 };

struct knob {
    int state;
    int steps;                                  /* since the last 00 */
    bool confused;                              /* wait for the next 00 */
    int last_direction;                         /* 0: no click so far */
    long last_time;
    int volume;
    int lost;
};

static int step_between(int from, int to)
{
    static const signed char table[4][4] = {
        {0, -1, 1, LOST}, {1, 0, LOST, -1}, {-1, LOST, 0, 1}, {LOST, 1, -1, 0}
    };

    return table[from][to];
}

static void click(struct knob *k, long now, int direction)
{
    bool quick = direction == k->last_direction && now - k->last_time <= QUICK;

    k->volume += direction * (quick ? FAR : 1);
    k->volume = k->volume < 0 ? 0 : k->volume > MOST ? MOST : k->volume;
    k->last_direction = direction;
    k->last_time = now;
    printf("%ld ms: %d\n", now, k->volume);
}

static void turn(struct knob *k, long now, int state)
{
    int step = step_between(k->state, state);

    k->state = state;
    if (step == LOST) {
        k->lost++;
        k->confused = true;
        printf("%ld ms: lost\n", now);
    } else {
        k->steps += step;
    }
    if (state == 0) {
        if (!k->confused && (k->steps == 4 || k->steps == -4)) {
            click(k, now, k->steps / 4);
        }
        k->steps = 0;
        k->confused = false;
    }
}

int main(void)
{
    struct knob k = {.volume = 50};
    char line[100];
    long before = 0;
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        long now = 0;
        char a = 0;
        char b = 0;
        char rest[2] = "";

        number++;
        if (sscanf(line, "%ld %c%c %1s", &now, &a, &b, rest) != 3 || now < before
            || now > LARGEST || (a != '0' && a != '1') || (b != '0' && b != '1')) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int state = (a - '0') * 2 + (b - '0');

        if (number == 1) {
            k.state = state;
            k.confused = state != 0;
        } else {
            turn(&k, now, state);
        }
        before = now;
    }
    printf("volume %d, lost %d\n", k.volume, k.lost);
    return 0;
}
