#ifndef RNG_H
#define RNG_H

void rng_init(unsigned int seed);

/* Равномерный выбор из [lo, hi]; требуется 0 <= lo <= hi < RAND_MAX. */
int rng_range(int lo, int hi);
int rng_d6(void);

#endif
