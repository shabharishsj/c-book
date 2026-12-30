#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool nth_folder(const char *list, int n, char *folder, size_t size)
{
    /* your code here */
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
