#include <stdio.h>

int deposit(int balance, int amount);
int withdraw(int balance, int amount);

int main(void)
{
    int balance = 100;

    balance = deposit(balance, 30);
    printf("balance: %d\n", balance);

    balance = withdraw(balance, 40);
    printf("balance: %d\n", balance);
    return 0;
}

int deposit(int balance, int amount)
{
    return balance + amount;
}

int withdraw(int balance, int amount)
{
    return balance - amount;
}
