#include <stdbool.h>
#include <stdio.h>

struct job {
    int period;
    int work;
    int piece;                          /* at most so much per round */
    int left;                           /* so much is still to be done */
    int due;
    int worst;
};

/* The same three jobs. Returns the worst response time of the valve. */
static int valve_worst(int display_piece)
{
    struct job jobs[] = {
        {.period = 10, .work = 1, .piece = 1, .left = 1},
        {.period = 50, .work = 2, .piece = 2, .left = 2},
        {.period = 200, .work = 30, .piece = display_piece, .left = 30}
    };
    int now = 0;

    while (now < 1000) {
        bool idle = true;

        for (int i = 0; i < 3; i++) {
            struct job *j = &jobs[i];

            if (now >= j->due) {
                int step = j->left < j->piece ? j->left : j->piece;

                now += step;
                j->left -= step;
                idle = false;
                if (j->left == 0) {                     /* the whole job is done */
                    j->worst = now - j->due > j->worst ? now - j->due : j->worst;
                    j->due += j->period;
                    j->left = j->work;
                }
            }
        }
        if (idle) {
            now++;
        }
    }
    return jobs[0].worst;
}

int main(void)
{
    const int pieces[] = {30, 10, 5, 2};

    for (int i = 0; i < 4; i++) {
        printf("pieces of %2d ms: valve seen %2d ms, calculated %2d ms\n", pieces[i],
               valve_worst(pieces[i]), 2 + pieces[i] + 1);
    }
    return 0;
}
