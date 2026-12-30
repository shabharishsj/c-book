#include <stdio.h>

int main(void)
{
    const char *line = "kitchen;20.5;43";
    char room[16] = "";
    double celsius = 0.0;
    int humidity = 0;
    char report[64] = "";

    if (sscanf(line, "%15[^;];%lf;%d", room, &celsius, &humidity) != 3) {
        printf("I cannot read this line.\n");
        return 1;
    }
    snprintf(report, sizeof report, "%s: %.1f C, %d %% humidity", room, celsius, humidity);
    printf("%s\n", report);
    return 0;
}
