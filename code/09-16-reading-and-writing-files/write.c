#include <stdio.h>

int main(void)
{
    FILE *file = fopen("shopping.txt", "w");        /* 1. open */

    if (file == NULL) {
        perror("shopping.txt");
        return 1;
    }
    fprintf(file, "bread %d\n", 2);                  /* 2. use */
    fputs("milk 1\n", file);
    if (fclose(file) != 0) {                         /* 3. close */
        perror("shopping.txt");
        return 1;
    }
    printf("saved\n");
    return 0;
}
