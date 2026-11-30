#include <assert.h>
#include <stdlib.h>
#include "rng.h"

void rng_init(unsigned int seed)
{
    srand(seed);
}

int rng_range(int lo, int hi)
{
    int span, limit, value;

    assert(lo >= 0 && lo <= hi && hi < RAND_MAX);
    span = hi - lo + 1;
    limit = RAND_MAX - RAND_MAX % span;

    /* Отбрасываем остаток диапазона, чтобы все результаты имели равные шансы. */
    do {
        value = rand();
    } while (value >= limit);
    return lo + value % span;
}

int rng_d6(void)
{
    return rng_range(1, 6);
}
