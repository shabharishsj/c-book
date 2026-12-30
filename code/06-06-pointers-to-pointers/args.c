#include <stdio.h>

int main(int argc, char *argv[])
{
    for (int i = 0; i < argc; i++) {
        printf("%d: %s\n", i, argv[i]);
    }
    printf("the end is NULL: %d\n", argv[argc] == NULL);
    return 0;
}
