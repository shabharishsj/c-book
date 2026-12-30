#ifndef BRIGHTNESS_H
#define BRIGHTNESS_H

int brightness_get(void);
void brightness_set(int percent);       /* limited to 0 to 100 */

#endif
