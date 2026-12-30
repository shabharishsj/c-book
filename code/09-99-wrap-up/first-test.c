#include <assert.h>
#include <stdio.h>
#include "storage.h"

int main(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};
    FILE *file = tmpfile();

    assert(file != NULL);
    fputs("version = 1\ntarget = 21.5\nmode = frost\n", file);
    rewind(file);
    assert(storage_read(file, &s) == STORAGE_OK);
    assert(s.target == 215 && s.mode == MODE_FROST);
    fclose(file);
    printf("All tests passed.\n");
    return 0;
}
