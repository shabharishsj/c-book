#ifndef MPU_H
#define MPU_H

#include <stdbool.h>
#include <stdint.h>

/* MPU_X_Y: X is for privileged code, Y for unprivileged code. ALL means read and
   write. Executing is decided separately. The numbers come from the manual. */
enum mpu_access {
    MPU_NOTHING = 0,
    MPU_ALL_NOTHING = 1,
    MPU_ALL_READ = 2,
    MPU_ALL_ALL = 3,
    MPU_READ_NOTHING = 5,
    MPU_READ_READ = 6
};

/* Describes region 0 to 7. If two overlap, the larger number counts.
   size: a power of two, at least 32. begin: divisible by size.
   false: this is not possible, and nothing was changed. */
bool mpu_region(unsigned int number, uint32_t begin, uint32_t size, enum mpu_access access,
                bool execute);

/* From now on, the rules hold. Where there is none, privileged code may do everything. */
void mpu_start(void);

#endif
