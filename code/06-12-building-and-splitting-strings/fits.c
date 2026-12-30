#include <stdbool.h>
#include <stdio.h>

bool make_label(char *to, size_t size, const char *room, int number)
{
    int needed = snprintf(to, size, "%s-%03d", room, number);

    return needed >= 0 && (size_t)needed < size;
}

int main(void)
{
    char room[16] = "";
    char label[10] = "";

    if (scanf("%15s", room) != 1) {
        return 1;
    }
    printf("%d [%s]\n", make_label(label, sizeof label, "hall", 7), label);
    printf("%d [%s]\n", make_label(label, sizeof label, room, 7), label);
    return 0;
}
