#ifndef FAKE_FLASH_H
#define FAKE_FLASH_H

#include <stdbool.h>

extern int fake_erases[2];              /* how many times for each page */

void fake_new_chip(void);
void fake_fail_after(int actions);      /* -1: never */
bool fake_power_is_off(void);
void fake_restart(void);

#endif
