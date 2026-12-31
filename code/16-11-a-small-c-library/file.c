#include <stdio.h>

void initialise_monitor_handles(void);  /* from the library: opens stdout */

int main(void)
{
    initialise_monitor_handles();
    printf("hello through the library\n");

    FILE *file = fopen("log.txt", "w");

    if (file == NULL) {
        printf("no file\n");
        return 1;
    }
    fprintf(file, "written by the chip\n");
    fclose(file);
    return 0;
}
