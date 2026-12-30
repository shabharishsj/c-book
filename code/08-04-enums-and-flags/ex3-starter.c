#include <stdio.h>

enum topping { CHEESE, HAM, MUSHROOMS, OLIVES };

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
    if (pizza == OLIVES) {
        printf("olives ");
    }
    printf("\n");
}

int main(void)
{
    unsigned int pizza = CHEESE | HAM;

    pizza = OLIVES;
    show(pizza);
    pizza |= ~HAM;
    show(pizza);
    return 0;
}
