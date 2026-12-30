#include <stdio.h>

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(int argc, char *argv[])
{
    size_t letters = 0;

    if (argc < 2) {
        printf("Nothing to do.\n");
        return 1;
    }
    for (int i = argc - 1; i >= 1; i--) {
        printf("%s%s", i < argc - 1 ? " " : "", argv[i]);
        letters += text_length(argv[i]);
    }
    printf("\n%zu letters\n", letters);
    return 0;
}
