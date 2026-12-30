#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool copy_text(char *to, size_t size, const char *from)
{
    if (strlen(from) >= size) {
        return false;
    }
    strcpy(to, from);
    return true;
}

int main(void)
{
    char name[8] = "";

    printf("%d [%s]\n", copy_text(name, sizeof name, "Ada"), name);
    printf("%d [%s]\n", copy_text(name, sizeof name, "Christopher"), name);
    return 0;
}
