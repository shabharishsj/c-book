#include <stdio.h>

const char *weekday(int number)
{
    static const char names[7][10] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
    };

    if (number < 1 || number > 7) {
        return NULL;
    }
    return names[number - 1];
}

int main(void)
{
    int number = 0;

    printf("Day: ");
    if (scanf("%d", &number) != 1 || weekday(number) == NULL) {
        printf("No such day.\n");
        return 1;
    }
    printf("%s\n", weekday(number));
    return 0;
}
