#include <stdio.h>

#define PORT 5
#define PIN_NAME(port) "pin_" #port

int main(void)
{
    printf("%s\n", PIN_NAME(PORT));
    return 0;
}
