#include <stdio.h>

int deposit(int balance, int amount);
void withdraw(int balance, int amount);

int main(void)
{
    int balance = 100;

    deposit(balance, 30);
    printf("balance: %d\n", balance);

    withdraw(balance, 40);
    printf("balance: %d\n", balance);
    return 0;
}

int deposit(int balance, int amount)
{
    balance += amount;
}

void withdraw(int balance, int amount)
{
    balance -= amount;
}
