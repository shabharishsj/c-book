#include <stdio.h>

#define LOG(...)                                   \
    do {                                           \
        printf("[%s:%d] ", __func__, __LINE__);    \
        printf(__VA_ARGS__);                       \
        printf("\n");                              \
    } while (0)

int main(void)
{
    int level = 120;

    LOG("start");
    LOG("level %d of %d", level, 100);
    return 0;
}
