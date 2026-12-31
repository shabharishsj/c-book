#include <stdbool.h>
#include <stdio.h>

enum { FILTER = 0x200, MASK = 0x7F8 };

static bool accepted(unsigned int id)
{
    return (id & MASK) == (FILTER & MASK);
}

int main(void)
{
    int count = 0;
    bool right = true;

    for (unsigned int id = 0; id <= 0x7FF; id++) {
        count += accepted(id);
        right = right && accepted(id) == (id >= 0x200 && id <= 0x207);
    }
    printf("%d accepted, %s\n", count, right ? "the right ones" : "wrong");
    return 0;
}
