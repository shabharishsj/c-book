#ifndef CAPTURE_H
#define CAPTURE_H

#include <stdbool.h>
#include <stdint.h>

/* What the handler has to remember. Begin with {0}. */
struct capture {
    uint16_t last;                      /* the count at the last rising edge */
    bool valid;                         /* false until the first edge */
    uint16_t period;                    /* in beats. 0: not known yet */
};

/* Called at each rising edge, with the content of the capture register. */
void capture_edge(struct capture *c, uint16_t captured);

/* In tenths of a hertz. 0 if nothing is known. */
uint32_t capture_frequency(const struct capture *c, uint32_t beats_per_second);

#endif
