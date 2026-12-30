#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *path = "/home/ada/notes.txt";

    printf("length: %zu\n", strlen(path));
    printf("equal: %d\n", strcmp("cat", "cat") == 0);
    printf("starts with /home: %d\n", strncmp(path, "/home", 5) == 0);

    const char *slash = strrchr(path, '/');
    const char *dot = strrchr(path, '.');

    if (slash != NULL && dot != NULL) {
        printf("file: %s\n", slash + 1);
        printf("ending: %s\n", dot);
    }
    if (strstr(path, "ada") != NULL) {
        printf("this one belongs to ada\n");
    }
    return 0;
}
