#include <stddef.h>

int largest(const int list[], size_t count)
{
    for (size_t i = 1; i < count; i++) {
        if (list[i] > list[0]) {
            list[0] = list[i];
        }
    }
    return list[0];
}
