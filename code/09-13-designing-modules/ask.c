#include <stdio.h>

struct tank {
    int litres;
    int capacity;
};

/* the user has to know how a tank works */
static void fill_by_asking(struct tank *t, int amount)
{
    if (t->litres + amount <= t->capacity) {
        t->litres += amount;
    } else {
        t->litres = t->capacity;
    }
}

/* the tank knows it itself: hands back how much was taken */
static int tank_fill(struct tank *t, int amount)
{
    int room = t->capacity - t->litres;
    int taken = amount < room ? amount : room;

    t->litres += taken;
    return taken;
}

int main(void)
{
    struct tank a = {.litres = 90, .capacity = 100};
    struct tank b = a;

    fill_by_asking(&a, 30);
    printf("%d\n", a.litres);

    int taken = tank_fill(&b, 30);

    printf("%d taken, %d\n", taken, b.litres);
    return 0;
}
