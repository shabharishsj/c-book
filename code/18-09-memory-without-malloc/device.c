#include <stdint.h>

enum { READINGS = 500, LINE = 80 };

/* volatile, so that the compiler keeps both in this small example */
static volatile uint16_t readings[READINGS];
static volatile char line[LINE];

int main(void);
int main(void)
{
    readings[0] = 1;
    line[0] = 'a';
    return readings[line[0] % READINGS];
}
