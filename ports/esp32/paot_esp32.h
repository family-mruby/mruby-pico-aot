/*
 * mruby-pico-aot on the ESP32-P4 and the ESP32-S3 under ESP-IDF: machine code
 * in PSRAM. The functions fit the members of paot_port (paot_bind.h) and
 * paot_pool (paot_make.h) that have their names.
 *
 *   paot_port port = {
 *       .code_align = PAOT_ESP32_CODE_ALIGN,
 *       .code_runs_at = paot_esp32_code_runs_at,
 *       .code_ready = paot_esp32_code_ready,
 *   };
 *   paot_pool pool = { .fn = paot_esp32_realloc };
 *
 * The code goes into the VM's memory, so the VM's memory has to be in PSRAM:
 * internal RAM does not run what is written to it as data.
 */
#ifndef PAOT_ESP32_H
#define PAOT_ESP32_H

#include <stdbool.h>
#include <stddef.h>

/* A line of the P4's L2 cache at most; the L1 lines are shorter. */
#define PAOT_ESP32_CODE_ALIGN 128

/* Where the CPU runs what is written at code; NULL: nowhere */
void *paot_esp32_code_runs_at(void *code, size_t size);
/* Makes what was written at code fit to run. Both on lines of PAOT_ESP32_CODE_ALIGN. */
bool paot_esp32_code_ready(void *code, size_t size);
/* realloc() in PSRAM; n 0 frees */
void *paot_esp32_realloc(void *ud, void *p, size_t n);

#endif
