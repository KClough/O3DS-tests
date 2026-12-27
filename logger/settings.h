/* For games/<game>/game.h: write a settings file of the game for this run. The player's own file is kept beside it once,
 * as <file>.before-o3ds. */
#include <3ds.h>
#include <stdio.h>
#include <unistd.h>
FILE *__real_fopen(const char *, const char *);
typedef void (*O3Say)(const char *, ...);
static inline void o3_put(const char *path, const char *text, O3Say say) {
    char old[160]; snprintf(old, sizeof old, "%s.before-o3ds", path);
    if (access(old, F_OK)) rename(path, old);
    FILE *f = __real_fopen(path, "w"); if (f) { fputs(text, f); fclose(f); }
    char one[200]; int n = 0; for (; text[n] && n < 190; n++) one[n] = text[n] == '\n' ? ';' : text[n]; one[n] = 0;
    say("settings for this run: %s = %s%s\n", path, one, f ? "" : "  NOT WRITTEN");
}
