#include "../../logger/settings.h"
#define O3_ID "superchase"
#define O3_TITLE "Super Chase"
#define O3_RUNS (1<<2)   /* on one core its two threads wait for each other for ever */
#define O3_CLAIM_NEW 1
#define O3_HINT "It may play by itself, or press a button."
static void o3_settings(int run, O3Say say) { (void)run; (void)say; }
static void o3_thread_made(void) {}
#define O3_HEAP_MB 54
