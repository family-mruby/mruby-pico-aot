/*
 * mruby-pico-aot as an mrbgem: Prism's memory for paot_make (paot_make.h).
 *
 *   paot_prism_lend(&pool);
 *   status = paot_make(&pool, ...);
 *   paot_prism_lend(NULL);
 *
 * While a pool is lent, all that Prism allocates comes from it, so nothing else
 * may compile Ruby in between. With MRC_USE_THREAD_LOCAL in the build config
 * this holds for the calling task only; without it, for the whole program.
 */
#ifndef PAOT_PRISM_H
#define PAOT_PRISM_H

#include "paot_make.h"

void paot_prism_lend(paot_pool *pool);

#endif
