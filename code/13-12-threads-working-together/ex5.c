#include <stdio.h>
#include <threads.h>

enum { MAX_PHILOSOPHERS = 20, NOBODY = -1 };

struct fork {
    mtx_t lock;                 /* protects user */
    int user;
};

struct philosopher {
    int number;
    int first;                  /* the fork with the smaller number */
    int second;
    int meals_wanted;
    int meals;
    int mistakes;
};

static struct fork forks[MAX_PHILOSOPHERS];

static void take_fork(struct philosopher *p, int number)
{
    struct fork *f = &forks[number];

    mtx_lock(&f->lock);
    if (f->user != NOBODY) {
        printf("two hands on fork %d\n", number);
        p->mistakes++;
    }
    f->user = p->number;
}

static void put_back(int number)
{
    struct fork *f = &forks[number];

    f->user = NOBODY;
    mtx_unlock(&f->lock);
}

static int live(void *argument)
{
    struct philosopher *p = argument;

    for (int i = 0; i < p->meals_wanted; i++) {
        take_fork(p, p->first);
        take_fork(p, p->second);
        p->meals++;
        put_back(p->second);
        put_back(p->first);
    }
    return 0;
}

int main(void)
{
    struct philosopher people[MAX_PHILOSOPHERS] = {{0}};
    thrd_t threads[MAX_PHILOSOPHERS];
    int count = 0;
    int wanted = 0;
    int meals = 0;
    int mistakes = 0;

    if (scanf("%d %d", &count, &wanted) != 2 || count < 2
        || count > MAX_PHILOSOPHERS || wanted < 1 || wanted > 10000) {
        printf("P (2 to 20) and M (1 to 10000), please\n");
        return 1;
    }
    for (int i = 0; i < count; i++) {
        forks[i].user = NOBODY;
        if (mtx_init(&forks[i].lock, mtx_plain) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        int left = i;
        int right = (i + 1) % count;

        people[i].number = i;
        people[i].first = left < right ? left : right;
        people[i].second = left < right ? right : left;
        people[i].meals_wanted = wanted;
        if (thrd_create(&threads[i], live, &people[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        thrd_join(threads[i], NULL);
        meals += people[i].meals;
        mistakes += people[i].mistakes;
    }
    printf("%d meals, %d mistakes\n", meals, mistakes);
    return 0;
}
