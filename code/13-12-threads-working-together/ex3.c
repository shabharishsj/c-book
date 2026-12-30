#include <stdio.h>
#include <threads.h>

struct account {
    int number;
    mtx_t lock;                 /* protects balance */
    int balance;
};

static struct account ada = {.number = 1, .balance = 100};
static struct account ben = {.number = 2, .balance = 100};

/* Always locks the account with the smaller number first. */
static void transfer(struct account *from, struct account *to, int amount)
{
    struct account *first = from->number < to->number ? from : to;
    struct account *second = first == from ? to : from;

    if (from == to) {
        return;                 /* the same lock twice would never end */
    }
    mtx_lock(&first->lock);
    thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* 10 ms */
    mtx_lock(&second->lock);
    from->balance -= amount;
    to->balance += amount;
    mtx_unlock(&second->lock);
    mtx_unlock(&first->lock);
}

static int ada_pays(void *argument)
{
    (void)argument;
    transfer(&ada, &ben, 10);
    return 0;
}

static int ben_pays(void *argument)
{
    (void)argument;
    transfer(&ben, &ada, 20);
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    mtx_init(&ada.lock, mtx_plain);
    mtx_init(&ben.lock, mtx_plain);
    thrd_create(&a, ada_pays, NULL);
    thrd_create(&b, ben_pays, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("Ada %d, Ben %d\n", ada.balance, ben.balance);
    return 0;
}
