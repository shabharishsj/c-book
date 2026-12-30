#include <stdio.h>

int read_seconds(void);
void print_two_digits(int n);
void print_time(int seconds);

int main(void)
{
    int seconds = read_seconds();

    if (seconds < 0) {
        printf("Wrong input.\n");
        return 1;
    }
    print_time(seconds);
    return 0;
}

int read_seconds(void)
{
    int seconds = 0;

    printf("Seconds: ");
    if (scanf("%d", &seconds) != 1 || seconds < 0) {
        return -1;
    }
    return seconds;
}

void print_two_digits(int n)
{
    printf("%02d", n);
}

void print_time(int seconds)
{
    printf("%d:", seconds / 3600);
    print_two_digits(seconds / 60 % 60);
    printf(":");
    print_two_digits(seconds % 60);
    printf("\n");
}
