#include <stdio.h>

int main(void)
{
    int pieces = 0;
    char answer = 'n';

    printf("Pieces: ");
    if (scanf("%d", &pieces) != 1) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("Express (y/n)? ");
    if (scanf(" %c", &answer) != 1) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("%d pieces, express: %d\n", pieces, answer == 'y');
    return 0;
}
