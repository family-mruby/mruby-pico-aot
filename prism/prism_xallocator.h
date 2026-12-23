/*
 * Goes in front of the prism_xallocator.h of mruby-compiler when its Prism is
 * compiled (mrbgem.rake). Prism's memory still comes from where that header
 * takes it, except while a program has lent it a pool (paot_prism.h): then
 * running out of memory ends the compile, not the program, and every block
 * can be given back.
 */
#ifndef PAOT_PRISM_XALLOCATOR_H
#define PAOT_PRISM_XALLOCATOR_H

#include_next "prism_xallocator.h"

#include <stdbool.h>
#include <stddef.h>

bool paot_prism_lent(void);
void *paot_prism_realloc(void *p, size_t n);    /* n 0 frees */
void *paot_prism_calloc(size_t k, size_t n);

/* The macros of the header behind this one */
static inline void *paot_was_malloc(size_t n) { return xmalloc(n); }
static inline void *paot_was_calloc(size_t k, size_t n) { return xcalloc(k, n); }
static inline void *paot_was_realloc(void *p, size_t n) { return xrealloc(p, n); }
static inline void paot_was_free(void *p) { xfree(p); }

#undef xmalloc
#undef xcalloc
#undef xrealloc
#undef xfree
#define xmalloc(n) paot_xmalloc(n)
#define xcalloc(k, n) paot_xcalloc((k), (n))
#define xrealloc(p, n) paot_xrealloc((p), (n))
#define xfree(p) paot_xfree(p)

/* Prism does not expect NULL for a size of 0 */
static inline void *paot_xmalloc(size_t n)
{
    return paot_prism_lent() ? paot_prism_realloc(NULL, n ? n : 1) : paot_was_malloc(n);
}

static inline void *paot_xcalloc(size_t k, size_t n)
{
    return paot_prism_lent() ? paot_prism_calloc(k, n) : paot_was_calloc(k, n);
}

static inline void *paot_xrealloc(void *p, size_t n)
{
    return paot_prism_lent() ? paot_prism_realloc(p, n) : paot_was_realloc(p, n);
}

static inline void paot_xfree(void *p)
{
    if (paot_prism_lent()) paot_prism_realloc(p, 0);
    else paot_was_free(p);
}

#endif
