#include <stdio.h>
#include <string.h>

static void status(const char *commit, const char *staged, const char *working)
{
    if (staged == NULL) {
        printf("[??]\n");
        return;
    }

    char first = ' ';
    char second = ' ';

    if (commit == NULL) {
        first = 'A';
    } else if (strcmp(commit, staged) != 0) {
        first = 'M';
    }
    if (working == NULL) {
        second = 'D';
    } else if (strcmp(staged, working) != 0) {
        second = 'M';
    }
    printf("[%c%c]\n", first, second);
}

int main(void)
{
    status("int x;", "int x;", "int y;");
    status("int x;", "int y;", "int y;");
    status("int x;", "int y;", "int z;");
    status(NULL, NULL, "int a;");
    status(NULL, "int a;", "int a;");
    status("int x;", "int x;", NULL);
    return 0;
}
