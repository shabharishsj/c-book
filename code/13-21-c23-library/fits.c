#include <stdio.h>
#include <string.h>

static void set_name(const char *text)
{
    char name[8] = "";

    if (memccpy(name, text, '\0', sizeof name) == nullptr) {
        name[sizeof name - 1] = '\0';
        printf("%s (cut off)\n", name);
        return;
    }
    printf("%s\n", name);
}

int main(void)
{
    set_name("pump");
    set_name("temperature");
    return 0;
}
