#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Returns the number, or -1 if all are taken. */
static int take(uint32_t *taken)
{
    uint32_t available = ~*taken;

    if (available == 0) {
        return -1;
    }
    *taken |= available & (0U - available);     /* its lowest 1 */
    return __builtin_ctz(available);
}

static void show(uint32_t taken)
{
    printf("%d taken:", __builtin_popcount(taken));
    for (uint32_t rest = taken; rest != 0; rest &= rest - 1) {
        printf(" %d", __builtin_ctz(rest));
    }
    printf("\n");
}

int main(void)
{
    uint32_t taken = 0;
    char command[10] = "";

    while (scanf("%9s", command) == 1) {
        if (strcmp(command, "take") == 0) {
            int number = take(&taken);

            if (number < 0) {
                printf("all taken\n");
            } else {
                printf("locker %d\n", number);
            }
        } else if (strcmp(command, "give") == 0) {
            unsigned int number = 0;

            if (scanf("%u", &number) != 1 || number > 31) {
                break;
            }

            uint32_t locker = UINT32_C(1) << number;

            printf("%s\n", (taken & locker) != 0 ? "ok" : "not taken");
            taken &= ~locker;
        } else if (strcmp(command, "show") == 0) {
            show(taken);
        }
    }
    return 0;
}
