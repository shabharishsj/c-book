#include <stdio.h>

int started_hours(int minutes)
{
    int hours = minutes / 60;

    if (minutes % 60 != 0) {
        hours++;
    }
    return hours;
}

int price_for(int hours)
{
    int price = hours * 2;

    return price > 15 ? 15 : price;
}

void print_ticket(int minutes)
{
    int hours = started_hours(minutes);

    printf("%d min: %d h, price %d\n", minutes, hours, price_for(hours));
}

int main(void)
{
    for (int minutes = 30; minutes <= 630; minutes += 150) {
        print_ticket(minutes);
    }
    return 0;
}
