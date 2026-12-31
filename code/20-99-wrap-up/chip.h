#ifndef CHIP_H
#define CHIP_H

/* Only on the chip, for the supervisor in main.c. */

/* At least once per second, but only if everything is all right. */
void board_feed(void);

/* It has been running well for a while: forget the restarts in a row. */
void board_running_well(void);

#endif
