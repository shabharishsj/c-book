#include "chip.h"

int check(int status)
{
    return is_ready(status, 1u);
}
