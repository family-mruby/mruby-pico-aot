/* Functions for the machine code of the Xtensa, whose CPU has no such
 * instructions (paot_cpu.h, paot_rt.h). None is ever moved. */
#ifndef PAOT_RT_XTENSA_H
#define PAOT_RT_XTENSA_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

/* in paot_rt.h */
static inline bool paot_shift_left(int64_t x, int64_t n, int64_t *r);
static inline bool paot_shift_right(int64_t x, int64_t n, int64_t *r);

static inline float paot_div32f(float a, float b) { return a / b; }
static inline float paot_sqrt32(float v) { return sqrtf(v); }
/* these return 0 when the result needs more than 64 bits */
static inline int32_t paot_mult64(int64_t a, int64_t b, int64_t *r) { return !__builtin_mul_overflow(a, b, r); }
static inline int32_t paot_shl64(int64_t x, int64_t n, int64_t *r) { return paot_shift_left(x, n, r); }
static inline int32_t paot_shr64(int64_t x, int64_t n, int64_t *r) { return paot_shift_right(x, n, r); }

#define PAOT_FNS_MEMBERS \
    float (*div32f)(float a, float b); \
    float (*sqrt32)(float v); \
    int32_t (*mult64)(int64_t a, int64_t b, int64_t *r); \
    int32_t (*shift_left)(int64_t x, int64_t n, int64_t *r); \
    int32_t (*shift_right)(int64_t x, int64_t n, int64_t *r);
#define PAOT_FNS_MORE , paot_div32f, paot_sqrt32, paot_mult64, paot_shl64, paot_shr64

#endif
