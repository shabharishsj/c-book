#include <assert.h>
#include <stdio.h>

char grade(int points)
{
    return 'F';
}

int main(void)
{
    assert(grade(100) == 'A');
    assert(grade(90) == 'A');
    assert(grade(89) == 'B');
    assert(grade(70) == 'B');
    assert(grade(69) == 'C');
    assert(grade(50) == 'C');
    assert(grade(49) == 'F');
    assert(grade(0) == 'F');
    printf("All tests passed.\n");
    return 0;
}
