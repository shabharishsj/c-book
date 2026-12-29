#include <stdio.h>

/* Works out how much water is left in the garden tank. */
int main(void)
{
    int tank_litres = 200;       // full, after the rain
    int shower_litres = 35;
    int garden_litres = 60;      // six watering cans of 10 litres

    tank_litres = tank_litres - shower_litres;
    tank_litres = tank_litres - garden_litres;

    printf("%d litres left\n", tank_litres);
    return 0;
}
