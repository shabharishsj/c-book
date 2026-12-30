#include <stdio.h>

void change(void *p, size_t size)
{
    unsigned char *b = p;

    for (size_t i = 0; i < size; i++) {
        b[i] = (unsigned char)(b[i] + 1);
    }
}

int main(void)
{
    char text[] = "HAL";
    int number = 5;

    change(text, 3);
    change(&number, 1);
    printf("%s %d\n", text, number);
    return 0;
}
