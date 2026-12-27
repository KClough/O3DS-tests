#include "../../logger/settings.h"
#define O3_ID "othunder"
#define O3_TITLE "Operation Thunderbolt"
#define O3_RUNS (1<<1 | 1<<2)
#define O3_CLAIM_NEW 1
#define O3_HINT "It may play by itself, or press a button."
static void o3_settings(int run, O3Say say) { (void)run; (void)say; }
static void o3_thread_made(void) {}
