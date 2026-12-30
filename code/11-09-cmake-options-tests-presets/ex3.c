#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static int clamp(int x)
{
    if (x < 0) {
        return 0;
    }
    if (x > 100) {
        return 100;
    }
    return x;
}

int main(void)
{
    static const struct {
        int input;
        int expected;
    } cases[] = {{-5, 0}, {0, 0}, {50, 50}, {100, 100}, {101, 100}};
    int count = (int)(sizeof cases / sizeof cases[0]);

    printf("testing clamp\n");
    for (int i = 0; i < count; i++) {
        assert(clamp(cases[i].input) == cases[i].expected);
    }
    printf("%d checks passed\n", count);
    return 0;
}
