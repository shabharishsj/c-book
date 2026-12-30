#include <stdio.h>

void print_all(const char *const *texts)
{
    for (; *texts != NULL; texts++) {
        printf("%s\n", *texts);
    }
}

int main(void)
{
    const char *const menu[] = {"Start", "Settings", "Info", NULL};

    print_all(menu);
    return 0;
}
