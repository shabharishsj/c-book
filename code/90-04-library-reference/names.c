#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef void (*any)(void);

int main(void)
{
    const any functions[] = {
        (any)fopen, (any)fclose, (any)printf, (any)fprintf, (any)snprintf, (any)fgets,
        (any)fputs, (any)puts, (any)fgetc, (any)getchar, (any)fputc, (any)putchar, (any)ungetc,
        (any)scanf, (any)sscanf, (any)fread, (any)fwrite, (any)fseek, (any)ftell, (any)fflush, (any)feof,
        (any)ferror, (any)remove, (any)rename, (any)perror,
        (any)malloc, (any)calloc, (any)realloc, (any)free, (any)strtol, (any)strtod, (any)abs,
        (any)labs, (any)qsort, (any)bsearch, (any)rand, (any)srand, (any)exit, (any)abort,
        (any)atexit, (any)getenv, (any)system,
        (any)strlen, (any)strcmp, (any)strncmp, (any)strcpy, (any)strcat, (any)strncpy,
        (any)strchr, (any)strrchr, (any)strstr, (any)strspn, (any)strcspn, (any)strpbrk,
        (any)strtok, (any)strerror, (any)memcpy, (any)memmove, (any)memset, (any)memcmp,
        (any)memchr,
        (any)isalpha, (any)isdigit, (any)isalnum, (any)isspace, (any)isblank, (any)isupper,
        (any)islower, (any)ispunct, (any)isprint, (any)isgraph, (any)iscntrl, (any)isxdigit,
        (any)toupper, (any)tolower,
        (any)sqrt, (any)cbrt, (any)hypot, (any)pow, (any)exp, (any)log, (any)log10, (any)log2,
        (any)sin, (any)cos, (any)tan, (any)atan2, (any)floor, (any)ceil, (any)trunc,
        (any)round, (any)lround, (any)fabs, (any)fmod, (any)fmin, (any)fmax,
        (any)time, (any)clock, (any)localtime, (any)gmtime, (any)mktime, (any)strftime,
        (any)difftime, (any)timespec_get,
    };
    size_t found = 0;

    for (size_t i = 0; i < sizeof functions / sizeof functions[0]; i++) {
        found += functions[i] != NULL;
    }
    printf("%zu functions found\n", found);
    return 0;
}
