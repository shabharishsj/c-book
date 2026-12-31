#include <stdio.h>

enum { RAW_LOW = 20, RAW_HIGH = 3920, MV_LOW = 0, MV_HIGH = 3000 };

static int to_millivolts(int raw)
{
    return MV_LOW + (raw - RAW_LOW) * (MV_HIGH - MV_LOW) / (RAW_HIGH - RAW_LOW);
}

int main(void)
{
    printf("%d %d %d\n", to_millivolts(20), to_millivolts(1970), to_millivolts(3920));
    return 0;
}
