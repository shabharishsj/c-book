#include <iostream>
#include "tally.h"

int main()
{
    struct tally *t = tally_new();

    if (t == nullptr) {
        return 1;
    }
    tally_add(t, 7);
    tally_add(t, 12);
    std::cout << tally_largest(t) << '\n';
    tally_free(t);
}
