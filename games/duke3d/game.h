#include "../../logger/settings.h"
#define O3_ID "duke3d"
#define O3_TITLE "Duke Nukem 3D"
#define O3_RUNS (1<<1 | 1<<2 | 1<<3)
#define O3_CLAIM_NEW 0
#define O3_HINT "Start a new game and walk around."
static void o3_settings(int run, O3Say say) { (void)run; (void)say; }
static void o3_thread_made(void) {}
