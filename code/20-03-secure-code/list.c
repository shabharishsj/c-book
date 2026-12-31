/* BROKEN - do not copy */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* count comes from the network */
static int64_t *make_list(uint16_t count)
{
    uint16_t bytes = (uint16_t)(count * 8);     /* 8 bytes each */
    int64_t *list = malloc(bytes);

    if (list == NULL) {
        return NULL;
    }
    printf("%d values, %d bytes\n", count, bytes);
    for (int i = 0; i < count; i++) {
        list[i] = 0;
    }
    return list;
}

int main(void)
{
    free(make_list(100));
    free(make_list(8193));
    return 0;
}
