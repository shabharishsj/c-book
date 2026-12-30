#include <stdio.h>

int main(void)
{
    FILE *file = fopen("numbers.txt", "w+");
    int number = 0;

    if (file == NULL) {
        return 1;
    }
    fputs("1\n2\n3\n", file);
    rewind(file);               /* back to the beginning */

    while (!feof(file)) {
        if (fscanf(file, "%d", &number) == EOF) {
            /* nothing was read, but the loop goes on */
        }
        printf("%d ", number);
    }
    printf("\n");
    fclose(file);
    remove("numbers.txt");
    return 0;
}
