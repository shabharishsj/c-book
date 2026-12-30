#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    size_t letters = 0;
    int options = 0;
    int texts = 0;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            options++;
        } else {
            texts++;
            letters += strlen(argv[i]);
        }
    }
    printf("%d options, %d texts, %zu letters\n", options, texts, letters);
    return 0;
}
