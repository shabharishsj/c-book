#include <assert.h>
#include <stdio.h>

int to_grams(double kilograms)
{
    if (kilograms >= 0.0 && kilograms <= 50.0) {
        return (int)(kilograms * 1000.0 + 0.5);
    }
    return -1;
}

void test_to_grams(void)
{
    assert(to_grams(0.0) == 0);
    assert(to_grams(1.0) == 1000);
    assert(to_grams(0.0004) == 0);
    assert(to_grams(0.0006) == 1);
    assert(to_grams(50.0) == 50000);
    assert(to_grams(50.001) == -1);
    assert(to_grams(-0.1) == -1);
    assert(to_grams(1e300) == -1);
}

int main(void)
{
    double kilograms = 0.0;

    test_to_grams();

    printf("Weight in kg: ");
    if (scanf("%lf", &kilograms) != 1 || to_grams(kilograms) == -1) {
        printf("Not possible.\n");
        return 1;
    }
    printf("%d g\n", to_grams(kilograms));
    return 0;
}
