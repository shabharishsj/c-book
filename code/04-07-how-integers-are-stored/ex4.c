#include <assert.h>
#include <stdio.h>

void print_bits(int number)
{
    assert(number >= -128 && number <= 127);

    int pattern = number < 0 ? number + 256 : number;

    for (int place = 128; place > 0; place /= 2) {
        printf("%d", pattern / place % 2);
        if (place == 16) {
            printf(" ");
        }
    }
    printf("\n");
}

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < -128 || number > 127) {
        return 1;
    }
    print_bits(number);
    return 0;
}
