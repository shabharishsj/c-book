#include <stdlib.h>

#include "check.h"
#include "duration.h"

int main(void)
{
    srand(1);                           /* always the same "chance" */
    for (int i = 0; i < 10000; i++) {
        int original = rand() % 1441;
        int back = -1;
        char text[40] = "";

        snprintf(text, sizeof text, "%d:%02d", original / 60, original % 60);
        CHECK(duration_parse(text, &back));
        CHECK_INT(original, back);
    }
    return check_result("there and back");
}
