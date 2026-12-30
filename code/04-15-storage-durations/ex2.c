#include <assert.h>
#include <stdio.h>

int next_ticket(void)
{
    static int last = 0;

    last++;
    if (last > 99) {
        last = 1;
    }
    return last;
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
