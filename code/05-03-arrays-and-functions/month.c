#include <assert.h>
#include <stdio.h>

int days_in_month(int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    assert(month >= 1 && month <= 12);
    return days[month - 1];
}

int main(void)
{
    printf("%d %d\n", days_in_month(2), days_in_month(12));
    return 0;
}
