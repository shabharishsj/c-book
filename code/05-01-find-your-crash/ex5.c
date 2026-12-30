#include <assert.h>
#include <stdio.h>

int days_until_empty(int portions, int people)
{
    int days = 0;

    assert(people > 0);
    while (portions >= people) {
        portions -= people;
        people++;
        days++;
    }
    return days;
}

int main(void)
{
    assert(days_until_empty(4, 5) == 0);
    assert(days_until_empty(5, 5) == 1);
    assert(days_until_empty(11, 5) == 2);
    printf("%d days\n", days_until_empty(100, 5));
    return 0;
}
