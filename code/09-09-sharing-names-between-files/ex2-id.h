#ifndef ID_H
#define ID_H

/* Hands out numbers: 1, 2, 3, ... or from another start value on. */
int id_next(void);

/* The next number will be start. */
void id_restart(int start);

/* How many numbers have been handed out altogether, also before a restart? */
int id_total(void);

#endif
