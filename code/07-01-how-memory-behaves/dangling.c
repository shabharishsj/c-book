#include <stdio.h>

const char *make_label(int number)
{
    char label[16] = "";

    snprintf(label, sizeof label, "room %d", number);
    return label;
}

int main(void)
{
    const char *text = make_label(7);

    printf("%s\n", text != NULL ? "an address" : "nothing");
    return 0;
}
