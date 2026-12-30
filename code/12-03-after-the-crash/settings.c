#include <stdio.h>

int main(void)
{
    FILE *file = fopen("App.conf", "r");

    if (file == NULL) {
        printf("no settings, using start values\n");
        return 0;
    }
    printf("settings read\n");
    fclose(file);
    return 0;
}
