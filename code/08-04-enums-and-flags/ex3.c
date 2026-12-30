#include <stdio.h>

enum topping {
    CHEESE = 1u << 0,
    HAM = 1u << 1,
    MUSHROOMS = 1u << 2,
    OLIVES = 1u << 3
};

static void show(unsigned int pizza)
{
    if (pizza & CHEESE) {
        printf("cheese ");
    }
    if (pizza & HAM) {
        printf("ham ");
    }
    if (pizza & MUSHROOMS) {
        printf("mushrooms ");
    }
    if (pizza & OLIVES) {
        printf("olives ");
    }
    printf("\n");
}

int main(void)
{
    unsigned int pizza = CHEESE | HAM;

    pizza |= OLIVES;
    show(pizza);
    pizza &= ~(unsigned int)HAM;
    show(pizza);
    return 0;
}
