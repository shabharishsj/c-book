#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *library = dlopen("libc.so.6", RTLD_NOW);
    double (*absolute)(double) = NULL;

    if (library == NULL) {
        return 1;
    }
    *(void **)&absolute = dlsym(library, "abs");
    if (absolute != NULL) {
        printf("%.0f\n", absolute(-7.0));
    }
    dlclose(library);
    return 0;
}
