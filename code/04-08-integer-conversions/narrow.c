#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int reading = 300;
    long long views = 5000000000;

    uint8_t stored = reading;
    int counter = views;

    printf("%d\n", stored);
    printf("%d\n", counter);
    return 0;
}
