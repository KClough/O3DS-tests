#include "../../logger/settings.h"
#define O3_ID "wipeout"
#define O3_TITLE "WipEout"
#define O3_RUNS (1<<1 | 1<<2 | 1<<3)
#define O3_CLAIM_NEW 1
#define O3_HINT "Do a race. Don't tap the bottom screen."
#include <stdbool.h>
extern bool n3ds_smooth;
static void o3_settings(int run, O3Say say) { (void)run; say("smooth edges off in every run (as the port does on an Old 3DS); filter as usual\n"); }
static void o3_thread_made(void) { n3ds_smooth = false; }   /* (runs 2 and 3 say "New 3DS" to the port, which would switch it on) */
