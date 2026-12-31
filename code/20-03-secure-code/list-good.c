#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VALUES 1000

/* count comes from the network. NULL if it is too large, or without memory. */
static int64_t *make_list(uint16_t count)
{
    if (count == 0 || count > MAX_VALUES) {
        return NULL;
    }
    return calloc(count, sizeof(int64_t));
}

int main(void)
{
    const uint16_t counts[] = {100, 8193, 0};

    for (int i = 0; i < 3; i++) {
        int64_t *list = make_list(counts[i]);

        printf("%d: %s\n", counts[i], list != NULL ? "ok" : "refused");
        free(list);
    }
    return 0;
}
