#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int temperature = 31;

    bool is_hot = temperature > 30;
    bool window_open = false;

    printf("hot: %d\n", is_hot);
    printf("window open: %d\n", window_open);

    window_open = true;
    printf("window open: %d\n", window_open);
    return 0;
}
