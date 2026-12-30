#include <stddef.h>

int price(unsigned int size)
{
    switch (size) {
    case 0: return 5;
    case 1: return 9;
    case 2: return 14;
    }
    unreachable();
}
