#ifndef NO_HEAP_H
#define NO_HEAP_H

#include <stdlib.h>

/* From here on, these names are an error. Include this header last, because
   other headers may still have to mention them. */
#pragma GCC poison malloc calloc realloc free

#endif
