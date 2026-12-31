#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *library = dlopen("libc.so.6", RTLD_NOW);
    int (*absolute)(int) = NULL;

    if (library == NULL) {
        return 1;
    }
    *(void **)&absolute = dlsym(library, "abs");
    if (absolute != NULL) {
        printf("%d\n", absolute(-7));
    }
    dlclose(library);
    return 0;
}
