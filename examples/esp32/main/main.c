/*
 * mruby-pico-aot without anything around it: runs program.rb on the mruby VM of
 * PicoRuby as it is, makes machine code of its marked methods, runs it again,
 * and prints both times and whether the answers agree on the console. Again and
 * again, every ten seconds.
 */
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include <mruby.h>
#include <mruby/array.h>
#include <mruby/class.h>
#include <mruby/compile.h>
#include <mruby/error.h>
#include <mruby/variable.h>

#include "paot_bind.h"
#include "paot_esp32.h"
#include "paot_make.h"
#include "paot_prism.h"

#define TASK_STACK (64 * 1024)

extern const char program[] asm("_binary_program_rb_start");

/* ---- what the VM needs of the board -------------------------------------- */

/* All of the VM's memory is in PSRAM: the machine code goes there too */
void *mrb_basic_alloc_func(void *p, size_t size) { return paot_esp32_realloc(NULL, p, size); }

/* The VM's own tasks (mruby-task) are not used here: no clock for them */
void mrb_hal_task_init(mrb_state *mrb) { (void)mrb; }
void mrb_hal_task_final(mrb_state *mrb) { (void)mrb; }
void mrb_task_enable_irq(void) {}
void mrb_task_disable_irq(void) {}
void mrb_hal_task_idle_cpu(mrb_state *mrb) { (void)mrb; vTaskDelay(1); }
void mrb_hal_task_sleep_us(mrb_state *mrb, mrb_int us) { (void)mrb; vTaskDelay(pdMS_TO_TICKS(us / 1000) + 1); }

/* ---- the machine code ---------------------------------------------------- */

static void log_line(const char *line) { printf("  %s\n", line); }

static void refused(void *ud, const paot_note *n)
{
    (void)ud;
    printf("  line %d: %s stays Ruby: %s\n", (int)n->line, n->method ? n->method : "", n->text);
}

/* After the program has run once: its classes have to be there */
static int make_native(mrb_state *mrb)
{
    paot_pool pool = { .fn = paot_esp32_realloc, .limit = 1024 * 1024 };
    paot_made made;
    paot_prism_lend(&pool);
    const paot_make_status s = paot_make(&pool, (const uint8_t *)program, strlen(program), NULL,
                                         esp_timer_get_time, refused, NULL, &made);
    paot_prism_lend(NULL);
    printf("make: status %d, %d methods, %u bytes; prism %d us, compile %d us, generate %d us; %u KB at most\n",
           (int)s, (int)made.methods, (unsigned)made.size, (int)made.parse_us, (int)made.compile_us,
           (int)made.generate_us, (unsigned)(pool.peak / 1024));
    int replaced = 0;
    if (made.head) {
        const paot_port port = {
            .log = log_line,
            .now_us = esp_timer_get_time,
            .code_align = PAOT_ESP32_CODE_ALIGN,
            .code_runs_at = paot_esp32_code_runs_at,
            .code_ready = paot_esp32_code_ready,
        };
        const paot_blob_error e = paot_load_made(mrb, made.head, &port, &replaced);
        if (e != PAOT_B_OK) printf("load: %s\n", paot_blob_error_text(e));
    }
    paot_pool_free(&pool);
    return replaced;
}

/* ---- running ------------------------------------------------------------- */

#define MOST 8
typedef struct {
    char name[16];
    int64_t us;
    double answer;
} result_t;

static bool failed(mrb_state *mrb)
{
    if (!mrb->exc) return false;
    mrb_print_error(mrb);
    mrb->exc = NULL;
    return true;
}

/* Example.new.NAME for each name, and the answer after the clock has stopped */
static int run_all(mrb_state *mrb, result_t r[MOST])
{
    struct RClass *c = mrb_class_get(mrb, "Example");
    const mrb_value list = mrb_const_get(mrb, mrb_obj_value(c), mrb_intern_lit(mrb, "NAMES"));
    int n = 0;
    for (; n < RARRAY_LEN(list) && n < MOST; n++) {
        const int arena = mrb_gc_arena_save(mrb);
        const mrb_sym name = mrb_symbol(RARRAY_PTR(list)[n]);
        const mrb_value o = mrb_obj_new(mrb, c, 0, NULL);
        const int64_t t = esp_timer_get_time();
        mrb_funcall_argv(mrb, o, name, 0, NULL);
        r[n].us = esp_timer_get_time() - t;
        if (failed(mrb)) return -1;
        const mrb_value v = mrb_funcall_argv(mrb, o, mrb_intern_lit(mrb, "answer"), 0, NULL);
        if (failed(mrb)) return -1;
        r[n].answer = mrb_float_p(v) ? mrb_float(v) : (double)mrb_integer(v);
        snprintf(r[n].name, sizeof(r[n].name), "%s", mrb_sym_name(mrb, name));
        mrb_gc_arena_restore(mrb, arena);
    }
    return n;
}

static void once(void)
{
    printf("PSRAM free: %u bytes\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    mrb_state *mrb = mrb_open();
    if (!mrb) {
        printf("no VM\n");
        return;
    }
    result_t ruby[MOST], native[MOST];
    mrb_load_string(mrb, program);
    if (!failed(mrb)) {
        const int n = run_all(mrb, ruby);
        const int replaced = make_native(mrb);
        printf("%d methods are native\n", replaced);
        if (n > 0 && run_all(mrb, native) == n) {
            printf("%-12s %10s %10s %7s  answers\n", "", "ruby us", "native us", "times");
            bool good = replaced > 0;
            for (int i = 0; i < n; i++) {
                /* float32 is not double: the last digits differ */
                const bool same = fabs(ruby[i].answer - native[i].answer) <= 1e-4 * fabs(ruby[i].answer);
                good = good && same;
                printf("%-12s %10" PRId64 " %10" PRId64 " %7.1f  %s (%.6g, %.6g)\n", ruby[i].name, ruby[i].us, native[i].us,
                       (double)ruby[i].us / (double)native[i].us, same ? "agree" : "DIFFER", ruby[i].answer, native[i].answer);
            }
            printf("example: %s\n", good ? "ok" : "FAILED");
        }
    }
    mrb_close(mrb);
}

static void run(void *arg)
{
    (void)arg;
    for (;;) {
        once();
        printf("stack never used: %u bytes\n\n", (unsigned)uxTaskGetStackHighWaterMark(NULL));
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void app_main(void)
{
    if (xTaskCreate(run, "example", TASK_STACK, NULL, 1, NULL) != pdPASS) printf("no memory for the task\n");
}
