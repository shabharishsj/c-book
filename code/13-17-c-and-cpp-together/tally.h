#ifndef TALLY_H
#define TALLY_H

#ifdef __cplusplus
extern "C" {
#endif

struct tally;

struct tally *tally_new(void);
void tally_add(struct tally *t, int value);
int tally_count(const struct tally *t);
int tally_largest(const struct tally *t);
void tally_free(struct tally *t);

#ifdef __cplusplus
}
#endif

#endif
