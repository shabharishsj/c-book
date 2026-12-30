#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool nth_folder(const char *list, int n, char *folder, size_t size)
{
    for (int i = 0; i < n; i++) {
        list = strchr(list, ':');
        if (list == NULL) {
            return false;
        }
        list++;
    }

    size_t length = strcspn(list, ":");

    if (length == 0) {
        list = ".";
        length = 1;
    }
    if (length >= size) {
        return false;
    }
    memcpy(folder, list, length);
    folder[length] = '\0';
    return true;
}

int main(void)
{
    const char *list = "/opt/lib:/usr/lib::lib";
    char folder[16] = "";

    assert(nth_folder(list, 0, folder, sizeof folder) && strcmp(folder, "/opt/lib") == 0);
    assert(nth_folder(list, 1, folder, sizeof folder) && strcmp(folder, "/usr/lib") == 0);
    assert(nth_folder(list, 2, folder, sizeof folder) && strcmp(folder, ".") == 0);
    assert(nth_folder(list, 3, folder, sizeof folder) && strcmp(folder, "lib") == 0);
    assert(!nth_folder(list, 4, folder, sizeof folder));
    assert(!nth_folder(list, 0, folder, 8));
    printf("All tests passed.\n");
    return 0;
}
