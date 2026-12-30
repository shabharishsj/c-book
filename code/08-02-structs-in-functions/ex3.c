#include <stdbool.h>
#include <stdio.h>

struct account {
    const char *owner;
    int balance;
};

bool transfer(struct account *from, struct account *to, int amount)
{
    if (from->balance < amount) {
        return false;
    }
    from->balance -= amount;
    to->balance += amount;
    return true;
}

void show(const struct account *a)
{
    printf("%s: %d\n", a->owner, a->balance);
}

int main(void)
{
    struct account ada = {"Ada", 100};
    struct account bob = {"Bob", 100};

    transfer(&bob, &ada, 50);
    show(&ada);
    show(&bob);
    if (!transfer(&bob, &ada, 500)) {
        printf("not enough\n");
    }
    return 0;
}
