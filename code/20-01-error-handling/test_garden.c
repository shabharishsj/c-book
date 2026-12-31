#include <stdio.h>

#include "garden.h"
#include "parts.h"

int main(void)
{
    enum status status = STATUS_HARDWARE;
    int mistakes = 0;

    for (int n = 1; status != STATUS_OK; n++) {
        struct garden g;

        part_calls = 0;
        part_open = 0;
        part_fail_at = n;
        status = garden_start(&g);
        printf("call %d fails: %s", n, status_text(status));

        if (status == STATUS_OK) {
            garden_stop(&g);
        } else if (g.history != NULL || g.log != NULL) {
            printf(", but the garden is not empty");
            mistakes++;
        }
        if (part_open != 0) {
            printf(", STILL OPEN: %d", part_open);
            mistakes++;
        }
        printf("\n");
    }
    printf("%d mistakes\n", mistakes);
    return mistakes == 0 ? 0 : 1;
}
