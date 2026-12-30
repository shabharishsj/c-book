#include <stdio.h>

int main(void)
{
    int count = 0;
    FILE *file = fopen("counter.txt", "r");

    if (file != NULL) {
        if (fscanf(file, "%d", &count) != 1) {
            count = 0;
        }
        fclose(file);
    }
    count++;

    file = fopen("counter.txt", "w");
    if (file == NULL) {
        perror("counter.txt");
        return 1;
    }
    fprintf(file, "%d\n", count);
    if (fclose(file) != 0) {
        perror("counter.txt");
        return 1;
    }
    printf("call number %d\n", count);
    return 0;
}
