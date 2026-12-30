#include "limits.h"

int largest_of_three(int a, int b, int c)
{
    return larger(larger(a, b), c);
}
