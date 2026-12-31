#include <stdio.h>

enum { SIZE = 3 };

int main(void)
{
    const char *story = "RRMRRRMMRMMM";
    int ring[SIZE];
    unsigned int in = 0;
    unsigned int out = 0;
    int number = 0;

    for (; *story != '\0'; story++) {
        if (*story == 'R') {
            number++;
            if (in - out == SIZE) {
                printf("(%d lost) ", number);
            } else {
                ring[in % SIZE] = number;
                in++;
            }
        } else if (in != out) {
            printf("%d ", ring[out % SIZE]);
            out++;
        } else {
            printf("- ");
        }
    }
    printf("\n");
    return 0;
}
