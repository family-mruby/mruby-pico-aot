/* Machine code in PSRAM (paot_esp32.h) */
#include <stdint.h>

#include "soc/soc_caps.h"
#include "esp_cache.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#if !SOC_MMU_DI_VADDR_SHARED
#include "hal/mmu_ll.h"
#endif

#include "paot_esp32.h"

/* The ESP32-S3 has one bus for data and another for instructions: the same
 * PSRAM is at an address of each, by one MMU table (soc/ext_mem_defs.h). */
void *paot_esp32_code_runs_at(void *code, size_t size)
{
#if SOC_MMU_DI_VADDR_SHARED
    (void)size;
    return code;
#else
    if (!esp_ptr_external_ram(code) || !esp_ptr_external_ram((uint8_t *)code + size - 1)) return NULL;
    const uint32_t at = mmu_ll_laddr_to_vaddr(mmu_ll_vaddr_to_laddr((uint32_t)code), MMU_VADDR_INSTRUCTION, MMU_TARGET_PSRAM0);
    return mmu_ll_check_valid_ext_vaddr_region(0, at, size, MMU_VADDR_INSTRUCTION) ? (void *)at : NULL;
#endif
}

/* Write the code back to PSRAM, then drop what the instruction side holds. */
bool paot_esp32_code_ready(void *code, size_t size)
{
    void *runs = paot_esp32_code_runs_at(code, size);
    if (esp_cache_msync(code, size, ESP_CACHE_MSYNC_FLAG_DIR_C2M) != ESP_OK ||
        esp_cache_msync(runs, size, ESP_CACHE_MSYNC_FLAG_DIR_M2C | ESP_CACHE_MSYNC_FLAG_TYPE_INST) != ESP_OK) return false;
#if !SOC_MMU_DI_VADDR_SHARED
    /* Is it the same memory? Better to stay Ruby than to jump into something else. */
    const volatile uint32_t *a = code, *b = runs;
    const size_t last = size / 4 - 1;
    if (a[0] != b[0] || a[last / 2] != b[last / 2] || a[last] != b[last]) return false;
#endif
    return true;
}

void *paot_esp32_realloc(void *ud, void *p, size_t n)
{
    (void)ud;
    if (n) return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    heap_caps_free(p);
    return NULL;
}
