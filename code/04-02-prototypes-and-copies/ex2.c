#include <stdbool.h>
#include <stdio.h>

void print_title(int year);
bool is_square(int n);
double average(int a, int b);

int main(void)
{
    print_title(2026);
    for (int n = 1; n <= 20; n++) {
        if (is_square(n)) {
            printf("%d ", n);
        }
    }
    printf("\n%.2f\n", average(3, 4));
    return 0;
}

void print_title(int year)
{
    printf("Numbers %d\n", year);
}

bool is_square(int n)
{
    int root = 1;

    while (root * root < n) {
        root++;
    }
    return root * root == n;
}

double average(int a, int b)
{
    return (a + b) / 2.0;
}
