#include <stdbool.h>
#include <stdio.h>

#define MAX_AT_ONCE 10

static int left = 100;

static bool take(int wanted)
{
    if (wanted < 1 || wanted > MAX_AT_ONCE || wanted > left) {
        return false;
    }
    left -= wanted;
    return true;
}

int main(void)
{
    const int wishes[] = {30, 80, -500};

    for (int i = 0; i < 3; i++) {
        bool ok = take(wishes[i]);

        printf("%d: %s, %d left\n", wishes[i], ok ? "ok" : "refused", left);
    }
    return 0;
}
