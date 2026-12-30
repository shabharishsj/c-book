#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool is_member = true;
    bool is_child = true;
    bool has_ticket = false;

    if (is_member || is_child && has_ticket) {
        printf("Come in!\n");
    }
    return 0;
}
