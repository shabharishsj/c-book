#include <assert.h>
#include <stdint.h>
#include <stdio.h>

enum { COUNT = 1000 };

static int numbers[COUNT];

void check(int depth, uintptr_t old_static, uintptr_t old_local)
{
    static int fixed = 0;
    int local = 0;

    if (depth == 0) {
        check(1, (uintptr_t)&fixed, (uintptr_t)&local);
    } else {
        assert((uintptr_t)&fixed == old_static);
        assert((uintptr_t)&local != old_local);
    }
}

int main(void)
{
    for (int i = 0; i < COUNT; i++) {
        assert(numbers[i] == 0);
    }
    check(0, 0, 0);
    printf("All three are true.\n");
    return 0;
}
