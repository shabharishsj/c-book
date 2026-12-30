#include <stdio.h>

int count_characters(const char *text)
{
    int count = 0;

    for (; *text != '\0'; text++) {
        if ((*text & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    const char *names[] = {"Tee", "Café", "Crêpe"};
    const int prices[] = {2, 3, 5};

    for (int i = 0; i < 3; i++) {
        printf("%s%*s| %2d\n", names[i], 9 - count_characters(names[i]), "", prices[i]);
    }
    return 0;
}
