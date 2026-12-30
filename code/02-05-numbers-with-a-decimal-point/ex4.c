#include <stdio.h>

int main(void)
{
    double dough_kg = 2.5;
    int roll_grams = 80;

    int dough_grams = (int)(dough_kg * 1000 + 0.5);

    printf("Rolls: %d\n", dough_grams / roll_grams);
    printf("Left over: %d g\n", dough_grams % roll_grams);
    return 0;
}
