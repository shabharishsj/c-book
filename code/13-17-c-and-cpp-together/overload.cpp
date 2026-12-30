#include <iostream>

int add(int a, int b)
{
    return a + b;
}

double add(double a, double b)
{
    return a + b;
}

int main()
{
    std::cout << add(2, 3) << '\n';
    std::cout << add(0.5, 0.25) << '\n';
}
