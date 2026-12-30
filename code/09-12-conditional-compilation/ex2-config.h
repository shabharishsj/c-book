#ifndef CONFIG_H
#define CONFIG_H

#ifndef HAS_DISPLAY
#define HAS_DISPLAY 1
#endif

#ifndef LINES
#define LINES 2
#endif

#if HAS_DISPLAY
#if LINES < 1 || LINES > 4
#error "LINES must be from 1 to 4"
#endif
#else
#undef LINES
#define LINES 0
#endif

#endif
