#include <stdio.h>
#include "button.h"

int main(void)
{
    const char *wire = "111101001010000000000000000000000000000000"
                       "010110111111111111111111111111111";
    struct button b = {0};

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        switch (button_update(&b, wire[ms] == '0')) {
        case BUTTON_PRESSED:
            printf("%d ms: pressed\n", ms);
            break;
        case BUTTON_RELEASED:
            printf("%d ms: released\n", ms);
            break;
        case BUTTON_NOTHING:
            break;
        }
    }
    return 0;
}
