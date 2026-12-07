/*
 * solver.c - Cache Lab Bonus: reverse-engineer a mystery cache.
 *
 * Strategy
 *  - Block size: load block 0, then find the first power-of-two offset that
 *    misses.
 *  - E: blocks j * 2^9 for j = 0.. all fall in the same set for every
 *    s <= 9, because 2^9 is a multiple of 2^s.  Load k of them and re-read
 *    the first: it survives exactly when k <= E.  Repeating the trial makes
 *    the test reliable even for RANDOM replacement.
 *  - s: with E known, load E+1 blocks spaced 2^d apart and re-read the
 *    first.  For d < s the blocks spread over several sets and all fit; for
 *    d >= s they share one set and the first is evicted.  The smallest
 *    such d is s.
 *  - write-allocate: after a flush, a store miss followed by a load of the
 *    same block hits exactly when stores allocate.
 *  - policy: fill a set with a0..aE-1, access a0 again, then insert one more
 *    block.  LRU evicts a1 and keeps a0; FIFO evicts a0; RANDOM splits.
 *    Probing a0 and a1 in separate trials separates the three.
 *
 * All blocks used for the E, s and policy probes are multiples of 2^9, so
 * they share a set whatever the value of s is.
 */
#include "solver.h"

#define BLOCK(j) ((uint32_t)((j) * 512) << b)

void solve(void)
{
    int b, s, E, policy, wa;
    int d, j, k, t;
    int trials, hit;
    int hit_a, hit_b;

    /* ---------- block offset bits b ---------- */
    b = 0;
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load((uint32_t)1 << b))
        b++;

    /* ---------- associativity E ---------- */
    trials = 400;
    E = 1;
    for (k = 1; k <= 17; k++) {
        hit = 1;
        for (t = 0; t < trials && hit; t++) {
            cache_flush();
            for (j = 0; j < k; j++)
                cache_load(BLOCK(j));
            if (!cache_load(0))
                hit = 0;
        }
        if (!hit)
            break;
        E = k;
    }

    /* ---------- set index bits s ---------- */
    s = 9;
    for (d = 0; d <= 9; d++) {
        hit = 1;
        for (t = 0; t < trials && hit; t++) {
            cache_flush();
            for (j = 0; j <= E; j++)
                cache_load((uint32_t)(j << d) << b);
            if (!cache_load(0))
                hit = 0;
        }
        if (!hit) {
            s = d;
            break;
        }
    }

    /* ---------- replacement policy ---------- */
    policy = POLICY_LRU;
    if (E > 1) {
        trials = 20 * E;
        hit_a = 0;
        hit_b = 0;
        for (t = 0; t < trials; t++) {
            cache_flush();
            for (j = 0; j < E; j++)
                cache_load(BLOCK(j));
            cache_load(BLOCK(0));
            cache_load(BLOCK(E));
            if (cache_load(BLOCK(0)))
                hit_a++;
        }
        for (t = 0; t < trials; t++) {
            cache_flush();
            for (j = 0; j < E; j++)
                cache_load(BLOCK(j));
            cache_load(BLOCK(0));
            cache_load(BLOCK(E));
            if (cache_load(BLOCK(1)))
                hit_b++;
        }
        if (hit_a == trials && hit_b == 0)
            policy = POLICY_LRU;
        else if (hit_a == 0 && hit_b == trials)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    /* ---------- write-allocate ---------- */
    cache_flush();
    cache_store(0);
    wa = cache_load(0);

    report(b, s, E, policy, wa);
}
