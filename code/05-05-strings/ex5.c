#include <assert.h>
#include <stdio.h>

enum { LETTERS = 26 };

char shift_letter(char c, char first, int places)
{
    int n = (c - first + places % LETTERS + LETTERS) % LETTERS;

    return (char)(first + n);
}

void shift(char text[], int places)
{
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] = shift_letter(text[i], 'a', places);
        } else if (text[i] >= 'A' && text[i] <= 'Z') {
            text[i] = shift_letter(text[i], 'A', places);
        }
    }
}

int main(void)
{
    char message[] = "Wkh nhb lv xqghu wkh pdw.";

    assert(shift_letter('X', 'A', 3) == 'A');
    assert(shift_letter('A', 'A', -3) == 'X');
    assert(shift_letter('b', 'a', 53) == 'c');

    for (int i = 1; i < LETTERS; i++) {
        shift(message, 1);
        printf("%2d: %s\n", i, message);
    }
    return 0;
}
