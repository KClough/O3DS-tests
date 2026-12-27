/* O3DS test logger. Linked in front of any 3DS port by the toolchain's specs file (see ../toolchain.sh): the port's
 * own source is not changed. Functions are taken over with the linker's --wrap.
 *
 *  - before the game: a menu (which run to make, a system check), the run's settings written to the game's own files
 *  - during the game: pictures shown, their gaps, 2D/3D, waits for the GPU, core 0's idle time, memory
 *  - threads for core 2 (New 3DS only) go to core 1 or core 0
 *  - failed allocations, missing files, crashes
 * Log: sdmc:/o3ds-test/<game>.txt, appended to. Written by a thread of its own, never by the game's.
 *
 * The CIAs ask for the Old 3DS's setup only (tools/o3ds.rsf), so a New 3DS runs them the same way: 268 MHz, no L2
 * cache, no core 2, 80 MB. The logger keeps the game from switching the faster clock on. */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <malloc.h>
#include <math.h>
#include <sys/stat.h>
#include <sys/iosupport.h>
#include "game.h"   /* O3_ID, O3_TITLE, O3_RUNS, O3_HINT, o3_settings(), o3_thread_made() */

#ifdef O3_HEAP_MB   /* another division of the memory: this much heap, the rest linear */
u32 __ctru_heap_size = O3_HEAP_MB << 20;
#endif
#ifndef O3_BUILD
#define O3_BUILD "?"
#endif
#define DIR "sdmc:/o3ds-test/"
#define LOGFILE DIR O3_ID ".txt"
#define DONEFILE DIR O3_ID ".done"
#define TICKS_MS ((double)SYSCLOCK_ARM11 / 1000.0)
#define VBLANK_TICKS 4481136.0   /* 268111856 / 59.83 */
#define WINDOW_S 5
#ifndef O3_FULL_SPEED
#define O3_FULL_SPEED 0   /* 1: a New 3DS runs at its own speed, for comparison */
#endif

int __real_main(int, char **);
Thread __real_threadCreate(ThreadFunc, void *, size_t, int, int, bool);
Result __real_APT_CheckNew3DS(bool *);
Result __real_APT_SetAppCpuTimeLimit(u32);
void __real_osSetSpeedupEnable(bool);
#ifdef O3_OLD_CTRU
void __real_gspPresentBuffer(unsigned, unsigned, const void *, const void *, u32, u32);
#else
bool __real_gspPresentBuffer(unsigned, unsigned, const void *, const void *, u32, u32);
#endif
void __real_gspWaitForEvent(GSPGPU_Event, bool);
bool __real_gxCmdQueueWait(gxCmdQueue_s *, s64);
FILE *__real_fopen(const char *, const char *);
void *__real_malloc(size_t);
void *__real_calloc(size_t, size_t);
void *__real_realloc(void *, size_t);
void *__real_memalign(size_t, size_t);
void *__real_linearAlloc(size_t);
void *__real_linearMemAlign(size_t, size_t);
void *__real_vramAlloc(size_t);
void *__real_vramMemAlign(size_t, size_t);
Result __real_ndspInit(void);
Result __real_CFGU_GetSystemModel(u8 *);
void __real_svcBreak(UserBreakType);
float o3_gpu_ms(void) __attribute__((weak));   /* o3c3d.c, for the ports that use citro3d */

/* ---- what this console is ---- */
static bool started, real_new, strict_old;  /* strict_old: an Old 3DS, or a New one held to its setup */
static int run_mode = 1;                    /* 1 as it is, 2 second thread on core 1, 3 the same with low settings */
int o3_low;                                 /* 1 in run 3, for the ports whose copy asks */
static u64 t_start;
static double secs(void) { return (svcGetSystemTick() - t_start) / TICKS_MS / 1000.0; }

/* ---- the log: lines into memory, a thread writes them ---- */
static LightLock log_lock; static char log_buf[16384]; static size_t log_len; static bool log_ready;
static void put(const char *t) {
    size_t n = strlen(t);
    LightLock_Lock(&log_lock);
    if (log_len + n < sizeof log_buf) memcpy(log_buf + log_len, t, n), log_len += n;
    LightLock_Unlock(&log_lock);
}
static void say(const char *f, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *f, ...) {
    char b[320]; int n = 0;
    if (!log_ready) return;
    if (started) n = snprintf(b, sizeof b, "[%7.1f] ", secs());
    va_list a; va_start(a, f); vsnprintf(b + n, sizeof b - n, f, a); va_end(a);
    put(b);
}
static LightLock file_lock;
static void flush(void) {
    static char out[sizeof log_buf];
    LightLock_Lock(&file_lock);
    LightLock_Lock(&log_lock); size_t n = log_len; memcpy(out, log_buf, n); log_len = 0; LightLock_Unlock(&log_lock);
    if (n) { FILE *f = __real_fopen(LOGFILE, "a"); if (f) { fwrite(out, 1, n, f); fclose(f); } }   /* closed each time: a crash keeps it */
    LightLock_Unlock(&file_lock);
}

/* ---- pictures ---- */
enum { B2D, B3D, KINDS };
typedef struct { u32 n, hist[6]; u64 ticks, worst; } Pics;   /* hist: shown 1, 2, 3, 4, 5-9, 10+ refreshes after the last */
static Pics win[KINDS], total[KINDS];
static volatile u64 last_pic; static volatile bool gap_skip = true; static volatile u32 last_mode, bottom_pics;
static volatile u64 gpu_wait, vbl_wait, idle_ticks; static double gpu_sum, gpu_max; static u32 gpu_n;
static LightLock pic_lock; static u32 lim_min_linear = 0xFFFFFFFF, lim_min_heap = 0xFFFFFFFF;
static u32 main_tid;

static void picture(const void *a, const void *b, u32 mode) {
    if (!started) return;
    u64 now = svcGetSystemTick(); int k = (mode & BIT(5)) && a != b ? B3D : B2D;
    LightLock_Lock(&pic_lock);
    u64 d = now - last_pic; last_mode = mode;
    if (!gap_skip && last_pic) {
        int v = (int)(d / VBLANK_TICKS + 0.5); if (v < 1) v = 1;
        Pics *p = &win[k]; p->n++; p->ticks += d; if (d > p->worst) p->worst = d;
        p->hist[v <= 4 ? v - 1 : v <= 9 ? 4 : 5]++;
        if (o3_gpu_ms) { double g = o3_gpu_ms(); gpu_sum += g; gpu_n++; if (g > gpu_max) gpu_max = g; }
    }
    gap_skip = false; last_pic = now;
    LightLock_Unlock(&pic_lock);
}
#ifdef O3_OLD_CTRU
void __wrap_gspPresentBuffer(unsigned s, unsigned w, const void *a, const void *b, u32 st, u32 m) { if (s == 0) picture(a, b, m); else bottom_pics++; __real_gspPresentBuffer(s, w, a, b, st, m); }
#else
bool __wrap_gspPresentBuffer(unsigned s, unsigned w, const void *a, const void *b, u32 st, u32 m) { if (s == 0) picture(a, b, m); else bottom_pics++; return __real_gspPresentBuffer(s, w, a, b, st, m); }
#endif
void __wrap_gspWaitForEvent(GSPGPU_Event id, bool next) {
    u64 t = svcGetSystemTick(); __real_gspWaitForEvent(id, next); t = svcGetSystemTick() - t;
    if (id == GSPGPU_EVENT_VBlank0 || id == GSPGPU_EVENT_VBlank1) vbl_wait += t; else gpu_wait += t;
}
bool __wrap_gxCmdQueueWait(gxCmdQueue_s *q, s64 to) { u64 t = svcGetSystemTick(); bool r = __real_gxCmdQueueWait(q, to); gpu_wait += svcGetSystemTick() - t; return r; }

/* ---- threads and the console's kind ---- */
Result __wrap_APT_CheckNew3DS(bool *o) {
    if (!started) return __real_APT_CheckNew3DS(o);
    if (o) *o = strict_old ? (run_mode >= 2 && O3_CLAIM_NEW) : real_new;   /* (a port that only asks for a thread on "new": it gets one, on core 1) */
    return 0;
}
void __wrap_osSetSpeedupEnable(bool on) { if (!started || !strict_old) __real_osSetSpeedupEnable(on); else if (on) say("the game asked for the New 3DS clock: refused\n"); }
static u32 limit_set; static int limit_ask;   /* limit_ask: a share of core 1 to try first (auto.txt's second number) */
Result __wrap_APT_SetAppCpuTimeLimit(u32 p) {
    if (started && strict_old && p < limit_set) { say("game asks for %lu %% of core 1: stays at %lu %%\n", (unsigned long)p, (unsigned long)limit_set); return 0; }
    Result r = __real_APT_SetAppCpuTimeLimit(p); if (started) say("game sets %lu %% of core 1: %08lX\n", (unsigned long)p, (unsigned long)r);
    return r;
}
static void crash(ERRF_ExceptionInfo *, CpuRegisters *);
static u8 crash_stack[16384] __attribute__((aligned(8)));
static ERRF_ExceptionData crash_data;
typedef struct { ThreadFunc f; void *arg; } Start;
static void begin(void *p) { Start s = *(Start *)p; free(p); threadOnException(crash, crash_stack + sizeof crash_stack, &crash_data); s.f(s.arg); }
Thread __wrap_threadCreate(ThreadFunc f, void *arg, size_t stack, int prio, int core, bool detached) {
    if (!started) return __real_threadCreate(f, arg, stack, prio, core, detached);
    Start *s = __real_malloc(sizeof *s); if (!s) return NULL;
    *s = (Start){f, arg};
    int want = core; Thread t = NULL;
    if (core == 2 && strict_old) core = run_mode >= 2 ? 1 : 0;
    t = __real_threadCreate(begin, s, stack, prio, core, detached);
    if (!t && core != 0) { say("thread on core %d refused, trying core 0\n", core); core = 0; t = __real_threadCreate(begin, s, stack, prio, 0, detached); }
    say("thread %p: stack %u K, priority 0x%X, wants core %d, runs on core %d%s\n", (void *)f, (unsigned)(stack >> 10), prio, want, core, t ? "" : " FAILED");
    if (!t) free(s);
    o3_thread_made();
    return t;
}
Result __wrap_CFGU_GetSystemModel(u8 *m) {
    Result r = __real_CFGU_GetSystemModel(m);
    if (started && run_mode == 3 && m) *m = 3;   /* "an Old 2DS": the ports that ask then use 400 columns, not 800 */
    return r;
}

/* ---- failures ---- */
static void flush(void);
static volatile int alloc_fails, open_fails;
static void *check(void *p, size_t n, const char *what, void *from) {
    if (!p && n && started && alloc_fails++ < 40) { say("OUT OF MEMORY: %s of %lu K failed (from %p), linear free %lu K, heap taken %lu K, in use %lu K\n", what, (unsigned long)(n >> 10), from, (unsigned long)(linearSpaceFree() >> 10), (unsigned long)(mallinfo().arena >> 10), (unsigned long)(mallinfo().uordblks >> 10)); if (alloc_fails <= 6) flush(); }   /* (at once: a crash often follows) */
    return p;
}
#define FROM __builtin_return_address(0)
void *__wrap_malloc(size_t n) { return check(__real_malloc(n), n, "malloc", FROM); }
void *__wrap_calloc(size_t a, size_t b) { return check(__real_calloc(a, b), a * b, "calloc", FROM); }
void *__wrap_realloc(void *p, size_t n) { return check(__real_realloc(p, n), n, "realloc", FROM); }
void *__wrap_memalign(size_t a, size_t n) { return check(__real_memalign(a, n), n, "memalign", FROM); }
void *__wrap_linearAlloc(size_t n) { return check(__real_linearAlloc(n), n, "linearAlloc", FROM); }
void *__wrap_linearMemAlign(size_t n, size_t a) { return check(__real_linearMemAlign(n, a), n, "linearMemAlign", FROM); }
static void *vcheck(void *p, size_t n) { static int full; if (!p && n && started && full++ < 3) say("video memory is full (%lu K wanted): normal, most ports then use main memory\n", (unsigned long)(n >> 10)); return p; }
void *__wrap_vramAlloc(size_t n) { return vcheck(__real_vramAlloc(n), n); }
void *__wrap_vramMemAlign(size_t n, size_t a) { return vcheck(__real_vramMemAlign(n, a), n); }
FILE *__wrap_fopen(const char *p, const char *m) {
    FILE *f = __real_fopen(p, m);
    if (!f && started && open_fails++ < 25) say("no file: %s (%s)\n", p, m);
    return f;
}
Result __wrap_ndspInit(void) { Result r = __real_ndspInit(); if (started) say("sound: %08lX%s\n", (unsigned long)r, R_FAILED(r) ? "  (is sdmc:/3ds/dspfirm.cdc there?)" : ""); return r; }
void __wrap_svcBreak(UserBreakType t) { if (started) { say("STOPPED by svcBreak %d from %p\n", (int)t, FROM); flush(); } __real_svcBreak(t); for (;;) svcSleepThread(1000000000LL); }
static void crash(ERRF_ExceptionInfo *e, CpuRegisters *r) {
    say("CRASH type %d, pc %08lX lr %08lX sp %08lX, fsr %08lX far %08lX\n", (int)e->type, (unsigned long)r->pc, (unsigned long)r->lr, (unsigned long)r->sp, (unsigned long)e->fsr, (unsigned long)e->far);
    for (int i = 0; i < 13; i += 4) say("  r%-2d %08lX %08lX %08lX %08lX\n", i, (unsigned long)r->r[i], i + 1 < 13 ? (unsigned long)r->r[i + 1] : 0, i + 2 < 13 ? (unsigned long)r->r[i + 2] : 0, i + 3 < 13 ? (unsigned long)r->r[i + 3] : 0);
    flush(); svcExitProcess();
}

/* ---- the figures ---- */
static void add(Pics *a, const Pics *b) { a->n += b->n; a->ticks += b->ticks; if (b->worst > a->worst) a->worst = b->worst; for (int i = 0; i < 6; i++) a->hist[i] += b->hist[i]; }
static void line(const char *tag, const Pics *p, const char *kind) {
    if (!p->n) return;
    double s = p->ticks / TICKS_MS / 1000.0;
    say("%s %s %5.1f pictures/s over %5.1f s, longest %4.0f ms | after 1:%lu 2:%lu 3:%lu 4:%lu 5-9:%lu 10+:%lu refreshes\n", tag, kind, p->n / s, s, p->worst / TICKS_MS,
        (unsigned long)p->hist[0], (unsigned long)p->hist[1], (unsigned long)p->hist[2], (unsigned long)p->hist[3], (unsigned long)p->hist[4], (unsigned long)p->hist[5]);
}
static void report(void) {
    static u64 last, idle0, gw0, vw0; static int quiet;
    u64 now = svcGetSystemTick(); double ms = last ? (now - last) / TICKS_MS : secs() * 1000; last = now;
    Pics p[KINDS]; double gs, gm; u32 gn, mode;
    LightLock_Lock(&pic_lock);
    memcpy(p, win, sizeof p); memset(win, 0, sizeof win); gs = gpu_sum; gm = gpu_max; gn = gpu_n; gpu_sum = gpu_max = 0; gpu_n = 0; mode = last_mode;
    LightLock_Unlock(&pic_lock);
    for (int i = 0; i < KINDS; i++) add(&total[i], &p[i]);
    u64 id = idle_ticks, gw = gpu_wait, vw = vbl_wait;
    struct mallinfo mi = mallinfo(); extern char *fake_heap_start, *fake_heap_end;
    u32 lin = linearSpaceFree(), heap = (u32)(fake_heap_end - fake_heap_start) - mi.uordblks;
    if (lin < lim_min_linear) lim_min_linear = lin;
    if (heap < lim_min_heap) lim_min_heap = heap;
    line("  ", &p[B2D], "2D"); line("  ", &p[B3D], "3D");
    if (!p[0].n && !p[1].n) say("   NO PICTURE for %d s\n", ++quiet * WINDOW_S); else quiet = 0;
    say("   core 0 idle %3.0f %% | waits a second: GPU %4.0f ms, screen %4.0f ms | GPU drawing %.1f ms, most %.1f | %s, slider %.2f | free: heap %lu K, linear %lu K, video %lu K\n",
        (id - idle0) / TICKS_MS / ms * 100, (gw - gw0) / TICKS_MS / ms * 1000, (vw - vw0) / TICKS_MS / ms * 1000, gn ? gs / gn : 0.0, gm,
        mode & BIT(5) ? "3D screen" : mode & BIT(6) ? "400 columns" : "800 columns", osGet3DSliderState(), (unsigned long)(heap >> 10), (unsigned long)(lin >> 10), (unsigned long)(vramSpaceFree() >> 10));
    idle0 = id; gw0 = gw; vw0 = vw;
}
static void summary(const char *why) {
    say("SO FAR (%s, run %d, %.0f s):\n", why, run_mode, secs());
    line("TOTAL", &total[B2D], "2D"); line("TOTAL", &total[B3D], "3D");
    say("TOTAL least free: heap %lu K, linear %lu K; failed allocations %d\n", (unsigned long)(lim_min_heap >> 10), (unsigned long)(lim_min_linear >> 10), alloc_fails);
}
static void writer(void *a) {
    (void)a;
    for (int s = 1;; s++) {
        svcSleepThread(1000000000LL);
        if (s % WINDOW_S == 0) report();
        if (s % 30 == 0) summary("still running");
        if (s == 60) { FILE *f = __real_fopen(DONEFILE, "a"); if (f) { fprintf(f, "%d\n", run_mode); fclose(f); } }
        if (s < 20 || s % WINDOW_S == 0) flush();
    }
}
/* Runs only when nothing else on core 0 wants to: its time is what the core has left. */
static void idle(void *a) {
    (void)a; u64 l = svcGetSystemTick();
    for (u32 i = 0;; i++) { u64 t = svcGetSystemTick(); if (t - l < 2700) idle_ticks += t - l; l = t; if ((i & 255) == 0) svcSleepThread(0); }
}
static void hook(APT_HookType h, void *p) {
    (void)p; static const char *n[] = {"to the HOME menu", "back from the HOME menu", "sleep", "awake", "closing"};
    say("%s\n", h < 5 ? n[h] : "?"); LightLock_Lock(&pic_lock); gap_skip = true; LightLock_Unlock(&pic_lock);
    if (h == APTHOOK_ONEXIT || h == APTHOOK_ONSUSPEND) { summary(h == APTHOOK_ONEXIT ? "closing" : "HOME"); flush(); }
}
static void at_end(void) { static bool done; if (done || !started) return; done = true; report(); summary("the game ended"); flush(); }

/* ---- the system check: what this console's cores, memory and card do ---- */
static volatile u32 sink; static volatile bool c1_stop; static volatile u32 c1_n;
static u32 __attribute__((noinline, noipa)) work(u32 n) { u32 x = 1; for (u32 i = 0; i < n; i++) x = x * 1664525 + (x >> 7) + i; __asm__ volatile("" : "+r"(x)); return x; }
static void core1(void *a) { (void)a; while (!c1_stop) { sink = work(2000); c1_n++; } }
static double time_ms(void (*f)(void)) { u64 t = svcGetSystemTick(); f(); return (svcGetSystemTick() - t) / TICKS_MS; }
static u8 *big; static void loop_job(void) { sink = work(2000000); }
static void copy_job(void) { for (int i = 0; i < 4; i++) memcpy(big + (1 << 20), big, 1 << 20); }
static void near_job(void) { for (int i = 0; i < 64; i++) memcpy(big + (64 << 10), big, 64 << 10); }
static void quick_check(void) {
    big = __real_malloc(2 << 20); if (!big) { say("check: no 2 MB\n"); return; } memset(big, 1, 2 << 20);
    double l = time_ms(loop_job), c = time_ms(copy_job), n = time_ms(near_job); free(big);
    say("speed: counting loop %.1f ms; copy 4 MB in 1 MB pieces %.1f ms, in 64 K pieces %.1f ms\n", l, c, n);
}
static void full_check(void) {
    static const int lim[] = {30, 50, 80};
    printf(" core 1...\n"); u64 t0 = svcGetSystemTick(); u32 base = 0;
    while (svcGetSystemTick() - t0 < SYSCLOCK_ARM11 / 2) { sink = work(2000); base++; }
    for (int i = 0; i < 3; i++) {
        Result r = __real_APT_SetAppCpuTimeLimit(lim[i]); u32 got = 0; APT_GetAppCpuTimeLimit(&got);
        c1_stop = false; c1_n = 0; Thread t = __real_threadCreate(core1, NULL, 4096, 0x30, 1, false);
        if (t) { svcSleepThread(500000000LL); c1_stop = true; threadJoin(t, U64_MAX); threadFree(t); }
        say("core 1 at %d %%: set %08lX, now %lu %%, thread %s, work done %.0f %% of core 0's\n", lim[i], (unsigned long)r, (unsigned long)got, t ? "runs" : "REFUSED", base ? 100.0 * c1_n / base : 0.0);
    }
    {   /* a load that lasts, second by second, at the runs' share */
        u32 per[5] = {0}; c1_stop = false; c1_n = 0; Thread t = __real_threadCreate(core1, NULL, 4096, 0x30, 1, false);
        if (t) { u32 l = 0; for (int i = 0; i < 5; i++) { svcSleepThread(1000000000LL); u32 n = c1_n; per[i] = n - l; l = n; } c1_stop = true; threadJoin(t, U64_MAX); threadFree(t); }
        double b2 = base ? 50.0 / base : 0; say("core 1 busy for 5 s, each second: %.0f %.0f %.0f %.0f %.0f %% of core 0's\n", per[0] * b2, per[1] * b2, per[2] * b2, per[3] * b2, per[4] * b2);
    }
    printf(" SD card...\n"); u8 *b = __real_malloc(256 << 10); FILE *f = __real_fopen(DIR "speed.tmp", "wb");
    if (b && f) {
        memset(b, 7, 256 << 10); u64 t = svcGetSystemTick(); for (int i = 0; i < 16; i++) fwrite(b, 1, 256 << 10, f); fclose(f); double w = (svcGetSystemTick() - t) / TICKS_MS;
        f = __real_fopen(DIR "speed.tmp", "rb"); t = svcGetSystemTick(); if (f) { while (fread(b, 1, 256 << 10, f) > 0) ; fclose(f); }
        double r = (svcGetSystemTick() - t) / TICKS_MS; say("card: writes %.1f MB/s, reads %.1f MB/s\n", 4000.0 / w, 4000.0 / r);
    }
    remove(DIR "speed.tmp"); free(b); quick_check();
}
static void console_line(void) {
    u8 model = 0xFF; cfguInit(); __real_CFGU_GetSystemModel(&model); cfguExit();
    static const char *names[] = {"Old 3DS", "Old 3DS XL", "New 3DS", "Old 2DS", "New 3DS XL", "New 2DS XL"};
    say("console: %s, system reports %s 3DS, memory layout %lu, app memory %lu K (%lu K free), kernel %08lX\n", model < 6 ? names[model] : "?", real_new ? "New" : "Old",
        (unsigned long)osGetApplicationMemType(), (unsigned long)(osGetMemRegionSize(MEMREGION_APPLICATION) >> 10), (unsigned long)(osGetMemRegionFree(MEMREGION_APPLICATION) >> 10), (unsigned long)osGetKernelVersion());
    extern char *fake_heap_start, *fake_heap_end;
    linearFree(__real_linearAlloc(16)); vramFree(__real_vramAlloc(16));   /* (the allocators start at their first use) */
    say("memory: heap %lu K, linear free %lu K, video free %lu K; %s\n", (unsigned long)((fake_heap_end - fake_heap_start) >> 10), (unsigned long)(linearSpaceFree() >> 10), (unsigned long)(vramSpaceFree() >> 10),
        real_new ? strict_old ? "a New 3DS held to the Old 3DS's setup" : "a New 3DS at its own speed" : "a real Old 3DS");
}

/* ---- the menu ---- */
static const char *run_name[] = {"", "1  Normal, one core", "2  Normal, sound/drawing on core 1", "3  Low settings"};
static bool menu(void) {                    /* false: leave */
    bool has[4] = {0}, done[4] = {0}; int runs[4], n = 0, at = 0, v;
    for (int i = 1; i <= 3; i++) if (O3_RUNS & (1 << i)) has[i] = true, runs[n++] = i;
    FILE *f = __real_fopen(DONEFILE, "r"); if (f) { while (fscanf(f, "%d", &v) == 1) if (v >= 1 && v <= 3) done[v] = true; fclose(f); }
    f = __real_fopen(DIR "auto.txt", "r");   /* emulator tests: the run's number, no menu; 0 = the system check, then the first run */
    if (f) { v = 1; if (fscanf(f, "%d %d", &v, &limit_ask) < 1) v = 1; fclose(f); if (v == 0) { say("system check:\n"); full_check(); v = 1; } run_mode = has[v & 3] ? v & 3 : runs[0]; return true; }
    for (int i = 0; i < n; i++) if (!done[runs[i]]) { at = i; break; }
    for (bool draw = true; aptMainLoop(); gspWaitForVBlank()) {
        if (draw) {
            draw = false;
            printf("\x1b[2J\x1b[1;1H\n OLD 3DS TEST: %s\n build %s\n\n", O3_TITLE, O3_BUILD);
            for (int i = 0; i < n; i++) printf(" %s %s%s\n", i == at ? ">" : " ", run_name[runs[i]], done[runs[i]] ? "  [done]" : "");
            printf("\n Do each run once, in this order.\n Play about 3 minutes:\n  - half with the 3D slider DOWN\n  - half with it UP (not on a 2DS)\n\n %s\n\n", O3_HINT);
            printf(" Then HOME, close the game, and start\n it again for the next run.\n\n A: start    X: system check\n START: leave\n\n Log: /o3ds-test/%s.txt\n", O3_ID);
        }
        hidScanInput(); u32 k = hidKeysDown();
#ifdef O3_MENUTEST   /* a build that presses by itself: DOWN, X, A */
        { static int f; ++f; if (f == 60) k = KEY_DOWN; if (f == 120) k = KEY_X; if (f == 180) k = KEY_A; if (k) say("menu test: keys %08lX, marked run %d\n", (unsigned long)k, runs[at]); }
#endif
        if (k & KEY_DOWN) at = (at + 1) % n, draw = true;
        if (k & KEY_UP) at = (at + n - 1) % n, draw = true;
        if (k & KEY_X) { printf("\x1b[2J\x1b[2;1H System check, a few seconds.\n"); say("system check:\n"); full_check(); flush(); printf(" Done.\n"); svcSleepThread(1000000000LL); draw = true; }
        if (k & KEY_START) return false;
        if (k & KEY_A) { run_mode = runs[at]; return true; }
    }
    return false;
}

int __wrap_main(int argc, char **argv) {
    LightLock_Init(&log_lock); LightLock_Init(&file_lock); LightLock_Init(&pic_lock);
    t_start = svcGetSystemTick(); mkdir("sdmc:/o3ds-test", 0777); log_ready = true;
    __real_APT_CheckNew3DS(&real_new);
    strict_old = !O3_FULL_SPEED || !real_new;   /* (the memory layout does not tell: a New 3DS keeps its own for these titles) */
    if (strict_old) __real_osSetSpeedupEnable(false);
    svcGetThreadId(&main_tid, CUR_THREAD_HANDLE);
    say("\n==== %s, build %s ====\n", O3_TITLE, O3_BUILD); console_line(); flush();
    const devoptab_t *out = devoptab_list[STD_OUT], *err = devoptab_list[STD_ERR];
    gfxInitDefault(); consoleInit(GFX_BOTTOM, NULL);
    bool go = menu();
    gfxExit(); devoptab_list[STD_OUT] = out; devoptab_list[STD_ERR] = err;   /* (the console's screen memory is gone) */
    if (!go) return 0;
    quick_check();
    if (strict_old && run_mode >= 2) {       /* as much of core 1 as the system gives */
        const int lim[] = {limit_ask ? limit_ask : 80, 70, 50, 30};
        for (int i = 0; i < 4 && !limit_set; i++) if (R_SUCCEEDED(__real_APT_SetAppCpuTimeLimit(lim[i]))) limit_set = lim[i];
        say("core 1: %lu %% for the game\n", (unsigned long)limit_set);
    }
    o3_low = run_mode == 3;
    say("RUN %d: %s\n", run_mode, run_name[run_mode]);
    o3_settings(run_mode, say);
    flush();
    static aptHookCookie cookie; aptHook(&cookie, hook, NULL);
    threadOnException(crash, crash_stack + sizeof crash_stack, &crash_data);
    __real_threadCreate(writer, NULL, 16 << 10, 0x18, 0, true);   /* (some ports raise their own thread: the log must not starve; it works for a moment every 5 s) */
    __real_threadCreate(idle, NULL, 4 << 10, 0x3F, 0, true);
    atexit(at_end);
    t_start = svcGetSystemTick(); started = true;
#ifdef O3_ARGS
    if (run_mode == 3) { static char *extra[] = O3_ARGS; static char *av[32]; int n = 0; if (argc > 0 && argv) av[n++] = argv[0]; else av[n++] = "game"; for (unsigned i = 0; i < sizeof extra / sizeof *extra; i++) av[n++] = extra[i]; argc = n; argv = av; }
#endif
    int r = __real_main(argc, argv);
    at_end(); return r;
}
