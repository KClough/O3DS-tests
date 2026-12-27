#include "../../logger/settings.h"
#define O3_ID "ship3out"
#define O3_TITLE "WipEout 3 (ship3out)"
#define O3_RUNS (1<<1 | 1<<2 | 1<<3)
#define O3_CLAIM_NEW 1
#define O3_HINT "Do a race."
static void o3_settings(int run, O3Say say) {
    o3_put("sdmc:/3ds/ship3out/tune.txt", run == 3 ? "skip_movies = 1\naa = 1\nbilinear = 0\nsharp = 0\nwide = 0\nrenderer = 1\n" : "skip_movies = 1\naa = 2\nbilinear = 0\nsharp = 1\nwide = 1\nrenderer = 1\n", say); }
static void o3_thread_made(void) {}
#define O3_HEAP_MB 31
