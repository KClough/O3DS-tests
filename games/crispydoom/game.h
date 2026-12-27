#include "../../logger/settings.h"
#define O3_ID "crispydoom"
#define O3_TITLE "Crispy Doom"
#define O3_RUNS (1<<1 | 1<<2 | 1<<3)
#define O3_CLAIM_NEW 0
#define O3_HINT "Start a new game and walk around."
static void o3_settings(int run, O3Say say) { (void)run; (void)say; }
static void o3_thread_made(void) {}
#define O3_ARGS {"-nomusic"}
