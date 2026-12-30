#ifndef LOG_H
#define LOG_H

/* Keeps the last few messages. Longer texts are cut off. */
void log_add(const char *text);

/* How many messages there have been, also the forgotten ones. */
int log_total(void);

void log_print(void);

#endif
