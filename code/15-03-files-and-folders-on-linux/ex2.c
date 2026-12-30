#include <stdio.h>
#include <sys/stat.h>

static void letters(mode_t mode, char text[10])
{
    const char *all = "rwxrwxrwx";

    for (int i = 0; i < 9; i++) {
        text[i] = (mode >> (8 - i)) & 1 ? all[i] : '-';
    }
    text[9] = '\0';
}

int main(void)
{
    char text[10];
    const mode_t tests[] = {0644, 0755, 0600, 0421, 0};

    for (int i = 0; i < 5; i++) {
        letters(tests[i], text);
        printf("%03o %s\n", (unsigned)tests[i], text);
    }
    return 0;
}
