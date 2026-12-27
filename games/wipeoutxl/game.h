#include "../../logger/settings.h"
#define O3_ID "wipeoutxl"
#define O3_TITLE "WipEout XL"
#define O3_RUNS (1<<1 | 1<<2 | 1<<3)
#define O3_CLAIM_NEW 1
#define O3_HINT "Do a race. Don't tap the bottom screen."
static void o3_settings(int run, O3Say say) { o3_put("sdmc:/3ds/wipeoutxl/gfx.txt", run == 3 ? "1 0 0 0\n" : "2 1 1 1\n", say); }
static void o3_thread_made(void) {}
#define O3_HEAP_MB 9
