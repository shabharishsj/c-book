#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { SENSOR_HEIGHT = 40, CONTACTS_NEEDED = 2 };

bool engines_off(int height, bool contact)
{
    static int contacts = 0;
    static bool off = false;

    if (height > SENSOR_HEIGHT || !contact) {
        contacts = 0;
    } else {
        contacts++;
    }
    if (contacts >= CONTACTS_NEEDED) {
        off = true;
    }
    return off;
}

int main(void)
{
    assert(!engines_off(1500, true));
    assert(!engines_off(1000, true));
    assert(!engines_off(41, true));
    assert(!engines_off(40, true));    /* the first valid contact */
    assert(!engines_off(30, false));
    assert(!engines_off(1, true));
    assert(engines_off(0, true));
    assert(engines_off(0, false));     /* it stays off */
    printf("Landed safely.\n");
    return 0;
}
