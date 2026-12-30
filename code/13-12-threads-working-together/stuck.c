#include <stdio.h>
#include <threads.h>

struct account {
    mtx_t lock;                 /* protects balance */
    int balance;
};

static struct account ada = {.balance = 100};
static struct account ben = {.balance = 100};

static void transfer(struct account *from, struct account *to, int amount)
{
    mtx_lock(&from->lock);
    thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* 10 ms */
    mtx_lock(&to->lock);
    from->balance -= amount;
    to->balance += amount;
    mtx_unlock(&to->lock);
    mtx_unlock(&from->lock);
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
