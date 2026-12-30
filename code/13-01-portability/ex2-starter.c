#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool char_is_signed(void)
{
    /* your code here */
    return false;
}

static bool low_byte_first(void)
{
    /* your code here */
    return false;
}

int main(void)
{
    printf("char: %s\n", char_is_signed() ? "signed" : "unsigned");
    printf("byte order: %s byte first\n", low_byte_first() ? "low" : "high");
    printf("int %zu, long %zu, pointer %zu bytes\n", sizeof(int), sizeof(long),
           sizeof(void *));
    return 0;
}
