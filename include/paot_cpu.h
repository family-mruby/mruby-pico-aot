/*
 * mruby-pico-aot: the CPUs there is machine code for, and which one this is
 * compiled for. A new CPU gets the next number: compiled files have it in
 * their head, so none is ever changed.
 */
#ifndef PAOT_CPU_H
#define PAOT_CPU_H

#define PAOT_CPU_NONE 0          /* nothing is made for it */
#define PAOT_CPU_RV32 1          /* RV32IMAFC, ilp32f: ESP32-P4 */
#define PAOT_CPU_X86_64 2        /* by a C compiler only, for the tests */
#define PAOT_CPU_XTENSA 3        /* LX7, windowed ABI: ESP32-S3 */

#if defined(__riscv) && __riscv_xlen == 32 && defined(__riscv_float_abi_single)
#define PAOT_CPU PAOT_CPU_RV32
#elif defined(__x86_64__)
#define PAOT_CPU PAOT_CPU_X86_64
#elif defined(__XTENSA__) && defined(__XTENSA_WINDOWED_ABI__) && !defined(__XTENSA_SOFT_FLOAT__)
#define PAOT_CPU PAOT_CPU_XTENSA
#else
#define PAOT_CPU PAOT_CPU_NONE
#endif

/* The header with what only the code of this CPU calls, besides the functions
 * all have (paot_fns in paot_rt.h, which includes it). It defines
 * PAOT_FNS_MEMBERS and PAOT_FNS_MORE. Not defined: there is none. */
#if PAOT_CPU == PAOT_CPU_XTENSA
#define PAOT_RT_OF_CPU "paot_rt_xtensa.h"
#endif

#endif
