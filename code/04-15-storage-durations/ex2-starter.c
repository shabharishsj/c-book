#include <assert.h>
#include <stdio.h>

int next_ticket(void)
{
    return 0;
}

int main(void)
{
    assert(next_ticket() == 1);
    assert(next_ticket() == 2);
    for (int i = 3; i <= 99; i++) {
        assert(next_ticket() == i);
    }
    assert(next_ticket() == 1);
    printf("All tests passed.\n");
    return 0;
}
