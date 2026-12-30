#include <stdio.h>

int main(void)
{
    int secret = 42;
    int guess = 0;
    int count = 0;

    do {
        printf("Guess: ");
        if (scanf("%d", &guess) != 1) {
            printf("Goodbye.\n");
            return 1;
        }
        count++;

        if (guess < secret) {
            printf("Too small.\n");
        } else if (guess > secret) {
            printf("Too large.\n");
        }
    } while (guess != secret);

    printf("Found after %d guesses.\n", count);
    return 0;
}
