#include <math.h>
#include <stdio.h>

int main(void)
{
    printf("static const uint16_t gamma[11] = {");
    for (int i = 0; i <= 10; i++) {
        printf("%s%d", i == 0 ? "" : ", ", (int)lround(1000 * pow(i / 10.0, 2.2)));
    }
    printf("};\n");
    return 0;
}
