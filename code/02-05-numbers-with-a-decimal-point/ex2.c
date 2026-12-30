#include <stdio.h>

int main(void)
{
    double litres_per_100km = 6.4;
    int distance_km = 375;
    double price_per_litre = 1.85;

    double litres = distance_km / 100.0 * litres_per_100km;
    double cost = litres * price_per_litre;

    printf("Petrol: %.1f litres\n", litres);
    printf("Cost:   %.2f\n", cost);
    return 0;
}
