#include <stdio.h>

int level = 7;
int alarm_at = 9;

void read_sensor(void);

int main(void)
{
    read_sensor();
    printf("level %d, alarm at %d\n", level, alarm_at);
    return 0;
}
