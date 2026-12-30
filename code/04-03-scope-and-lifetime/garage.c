#include <stdio.h>

int minutes;
int hours;
int price;

void work_out_hours(void)
{
    hours = minutes / 60;
    if (minutes % 60 != 0) {
        hours++;
    }
}

void work_out_price(void)
{
    work_out_hours();
    price = hours * 2;
    if (price > 15) {
        price = 15;
    }
}

void print_all(void)
{
    printf("%d min: %d h, price %d\n", minutes, hours, price);
}

int main(void)
{
    for (minutes = 30; minutes <= 630; minutes += 150) {
        work_out_price();
        print_all();
    }
    return 0;
}
