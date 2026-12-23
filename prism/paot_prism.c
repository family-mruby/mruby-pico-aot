/* Which pool Prism takes its memory from (paot_prism.h) */
#include <string.h>

#include <mruby.h>

#include "paot_prism.h"

#ifndef MRC_THREAD_LOCAL            /* mruby's, by MRC_USE_THREAD_LOCAL */
#define MRC_THREAD_LOCAL
#endif

/* Called by Prism, through prism_xallocator.h */
bool paot_prism_lent(void);
void *paot_prism_realloc(void *p, size_t n);
void *paot_prism_calloc(size_t k, size_t n);

static MRC_THREAD_LOCAL paot_pool *lent;

void paot_prism_lend(paot_pool *pool) { lent = pool; }

bool paot_prism_lent(void) { return lent != NULL; }

void *paot_prism_realloc(void *p, size_t n) { return paot_pool_realloc(lent, p, n); }

void *paot_prism_calloc(size_t k, size_t n)
{
    if (n && k > SIZE_MAX / n) k = SIZE_MAX, n = 1;     /* more than there is */
    const size_t size = k && n ? k * n : 1;
    void *p = paot_pool_realloc(lent, NULL, size);
    if (p) memset(p, 0, size);
    return p;
}
