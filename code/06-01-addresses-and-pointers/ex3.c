#include <stdio.h>

int main(void)
{
    int savings = 100;
    int salary = 200;
    int *account = NULL;
    int choice = 1;

    if (choice == 2) {
        account = &salary;
    } else {
        account = &savings;
    }
    *account += 50;
    printf("%d %d\n", savings, salary);
    return 0;
}
