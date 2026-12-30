#include <stdio.h>

int days_until_empty(int portions, int people)
{
    int days = 0;

    while (portions >= 0) {
        portions -= people;
        people += days;
        days++;
    }
    return days;
}

int main(void)
{
    printf("%d days\n", days_until_empty(100, 5));
    return 0;
}
