#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int mark = 50;
    char letter = 'q';

    bool valid = mark >= 0 && mark <= 100;
    bool small_letter = letter >= 'a' && letter <= 'z';

    printf("%d %d\n", valid, small_letter);
    return 0;
}
