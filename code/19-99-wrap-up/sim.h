#ifndef SIM_H
#define SIM_H

#include <stdbool.h>

/* Only on the PC: what main needs from the simulated board. */
bool sim_is_on(void);                   /* false: the input is at its end */
bool sim_has_restarted(void);
void sim_sleep(void);                   /* a millisecond passes, or a line is read */
bool sim_read(char *c);                 /* never waits. false: nothing there */

#endif
