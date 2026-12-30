#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    size_t letters = 0;

    for (int i = 1; i < argc; i++) {
        letters += strlen(argv[i]);
    }
    printf("%d arguments, %zu letters\n", argc, letters);
    return 0;
}
