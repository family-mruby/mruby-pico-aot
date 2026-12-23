/* The table of the backends (paot_backend.h). A new one is a row here. */
#include <string.h>

#include "paot_backend.h"
#include "paot_mach.h"

/* A board has the one for its own CPU, so that no other is linked. A PC, which
 * is the CPU of none, has all. */
#define HAS(cpu) (PAOT_CPU == (cpu) || PAOT_CPU == PAOT_CPU_X86_64 || PAOT_CPU == PAOT_CPU_NONE)

static const paot_backend all[] = {
#if HAS(PAOT_CPU_RV32)
    { .name = "rv32", .cpu = PAOT_CPU_RV32, .emit = paot_emit_machine, .method = paot_rv32 },
#endif
#if HAS(PAOT_CPU_XTENSA)
    { .name = "xtensa", .cpu = PAOT_CPU_XTENSA, .emit = paot_emit_machine, .method = paot_xtensa, .apart = true },
#endif
};
enum { COUNT = sizeof all / sizeof *all };

const paot_backend *paot_backend_here(void)
{
    for (int i = 0; i < COUNT; i++)
        if (all[i].cpu == PAOT_CPU) return &all[i];
    return &all[0];
}

const paot_backend *paot_backend_named(const char *name)
{
    for (int i = 0; i < COUNT; i++)
        if (!strcmp(all[i].name, name)) return &all[i];
    return NULL;
}
