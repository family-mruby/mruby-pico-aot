/*
 * The backends that write machine code, and which of them to use. Backends
 * that write something else for a C compiler or a person (backends/c) are
 * called by their own names (paot.h).
 */
#ifndef PAOT_BACKEND_H
#define PAOT_BACKEND_H

#include "paot.h"
#include "paot_cpu.h"

struct paot_img;
struct paot_mach;

typedef struct paot_backend {
    const char *name;            /* paotc --name */
    uint16_t cpu;                /* PAOT_CPU_*: what runs the code */
    /* Writes the compiled file but for its head (paot_bind.h): nrelocs,
     * image_size, unit, the relocations, the image. Methods it cannot make are
     * refused with a note like the others and are not in it. Changes the
     * unit. b is this row. */
    paot_status (*emit)(const struct paot_backend *b, paot_unit *u, unsigned flags, paot_write w, void *ud);

    /* For paot_emit_machine (backends/machine) as emit; others leave them 0 */
    /* The code of one method at the end of the image. Refuses with
     * paot_refuse(); then what it added is cut off. All paot_new() gives it is
     * freed after the method. */
    void (*method)(struct paot_img *g, struct paot_mach *m);
    /* The CPU runs code at another address than it reads data at. All code
     * comes first then, and the image's first word says how much that is:
     * pointers below it are to code, the others to data. */
    bool apart;
} paot_backend;

/* The one of the CPU this runs on. A PC has none: there it is the first */
const paot_backend *paot_backend_here(void);
/* NULL: there is none of that name in this program */
const paot_backend *paot_backend_named(const char *name);

#endif
