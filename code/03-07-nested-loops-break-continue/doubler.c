#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    while (true) {
        int number = 0;

        printf("Number (0 to stop): ");
        if (scanf("%d", &number) != 1 || number == 0) {
            break;
        }
        printf("Doubled: %d\n", number * 2);
    }

    printf("Goodbye.\n");
    return 0;
}
