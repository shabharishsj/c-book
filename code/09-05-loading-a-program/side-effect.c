#include <assert.h>
#include <stdio.h>

static int stock = 3;

static int take_one(void)
{
    if (stock == 0) {
        return 0;
    }
    stock--;
    return 1;
}

int main(void)
{
    assert(take_one());
    assert(take_one());
    printf("%d left\n", stock);
    return 0;
}
