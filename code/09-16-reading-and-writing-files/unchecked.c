#include <stdio.h>

int main(void)
{
    FILE *file = fopen("does-not-exist.txt", "r");
    char line[80] = "";

    printf("reading ...\n");
    fflush(stdout);
    if (fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    return 0;
}
