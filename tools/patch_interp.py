# patch_interp.py <scratch port dir>: adds the interpreter-only build (INTERP=1, FAST=1 for ROM fetch) to a Taito Z-family copy
import sys, os, re
d = sys.argv[1]
def rw(p, f):
    p = os.path.join(d, p); s = open(p).read(); t = f(s); assert t != s, p; open(p, 'w').write(t)
def cpu(s):
    old = "#ifndef TZ_RECOMP\n    (void)cpu;\n    return m68k_execute(num_cycles);\n#else"
    assert old in s
    s = s.replace(old, """#ifndef TZ_RECOMP
    (void)cpu;
#ifdef TZ_IDLE_SKIP
    if (RESET_CYCLES) { int rc = RESET_CYCLES; RESET_CYCLES = 0; num_cycles -= rc; if (num_cycles <= 0) return rc; }
    int left = num_cycles;
    if (!CPU_STOPPED && CPU_INT_LEVEL <= FLAG_INT_MASK) left = tz_idle_skip(cpu, num_cycles);
    if (left <= 0) return num_cycles;
    return (num_cycles - left) + m68k_execute(left);
#else
    return m68k_execute(num_cycles);
#endif
#else""")
    old = "    m68k_set_context(g_tz->m68k_ctx[cpu]);\n    loaded = cpu;"
    if old not in s:      # Aqua Jack: contexts are copied in parts, and a waiting loop's pass may run on into the next slice
        old = "    ctx_copy(&m68ki_cpu, g_tz->m68k_ctx[cpu]);\n    loaded = cpu;"; assert old in s
        a = "    int left = num_cycles;\n    if (!CPU_STOPPED"; assert a in s
        s = s.replace(a, "    int all = num_cycles;\n    if (tz_idle_debt[cpu]) {\n        if (num_cycles <= tz_idle_debt[cpu]) { tz_idle_debt[cpu] -= num_cycles; return all; }\n        num_cycles -= tz_idle_debt[cpu]; tz_idle_debt[cpu] = 0;\n    }\n" + a, 1)
        s = s.replace("    if (left <= 0) return num_cycles;\n    return (num_cycles - left) + m68k_execute(left);", "    if (left <= 0) return all;\n    return (all - left) + m68k_execute(left);", 1)
    s = s.replace(old, old + "\n#ifdef TZ_FAST_FETCH\n    if (g_tz->rom) { tz_fetch_base = cpu ? g_tz->rom->sub : g_tz->rom->main; tz_fetch_size = (cpu ? g_tz->rom->sub_size : g_tz->rom->main_size) & ~1u; } else tz_fetch_size = 0;\n#endif")
    old = "static int running = -1, loaded = -1;"; assert old in s
    return s.replace(old, old + "\n#ifdef TZ_FAST_FETCH\nconst unsigned char *tz_fetch_base; unsigned tz_fetch_size;\n#endif")
rw('src/cpu68k.c', cpu)
def bld(s):
    s = s.replace('-DTZ_RECOMP -DTZ_IDLE_SKIP', '${RCFLAG} -DTZ_IDLE_SKIP')
    assert 'build/gen/$G/rc_main.c build/gen/$G/rc_sub.c' in s
    s = s.replace('build/gen/$G/rc_main.c build/gen/$G/rc_sub.c', '${RCSRC}')
    s = s.replace('B="$(cd', 'if [ "${INTERP:-0}" = 1 ]; then RCFLAG="${FAST:+-DTZ_FAST_FETCH}"; RCSRC=""; OUTN="$G-interp${FAST:+-fast}"; else RCFLAG="-DTZ_RECOMP"; RCSRC="build/gen/$G/rc_main.c build/gen/$G/rc_sub.c"; OUTN="$G"; fi\nB="$(cd', 1)
    s = s.replace('O="$B/out/obj-$G"', 'O="$B/out/obj-$OUTN"')
    for e in ['elf', 'smdh', '3dsx']: s = s.replace('"$B/out/$G.%s"' % e, '"$B/out/$OUTN.%s"' % e)
    return s.replace('built $B/out/$G.3dsx', 'built $B/out/$OUTN.3dsx')
rw('n3ds/build.sh', bld)
rw('bench/run-azahar.sh', lambda s: s.replace('cp "$R/n3ds/out/$G.3dsx" "$SD/"', 'cp "$R/n3ds/out/${X:-$G}.3dsx" "$SD/$G.3dsx"'))
