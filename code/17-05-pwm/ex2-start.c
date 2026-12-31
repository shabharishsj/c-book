#include <stdio.h>

/* The compare value for this angle. */
static int servo_compare(int degrees)
{
    /* TODO */
    (void)degrees;
    return 0;
}

int main(void)
{
    const int angles[] = {0, 45, 90, 180, 1, 200, -30};

    for (int i = 0; i < 7; i++) {
        printf("%d: %d\n", angles[i], servo_compare(angles[i]));
    }
    return 0;
}
