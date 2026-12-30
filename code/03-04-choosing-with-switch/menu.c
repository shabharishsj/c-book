#include <stdio.h>

int main(void)
{
    char choice = '?';

    printf("(o)pen, (c)lose, (q)uit: ");
    if (scanf(" %c", &choice) != 1) {
        return 1;
    }

    switch (choice) {
    case 'o':
        printf("The door opens.\n");
        break;
    case 'c':
        printf("The door closes.\n");
        break;
    case 'q':
        printf("Goodbye.\n");
        break;
    default:
        printf("I do not know that.\n");
        break;
    }

    printf("Done.\n");
    return 0;
}
