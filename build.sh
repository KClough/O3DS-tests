#!/usr/bin/env bash
# build.sh <game>...   builds out/elf/<game>.elf with the logger linked in. Sources are private copies in src/ (cp -c), made once.
set -uo pipefail
R="$(cd "$(dirname "$0")" && pwd)"; P="$(dirname "$R")"; C="$P/CI-Releases"; export JOBS=${JOBS:-3}; mkdir -p "$R/out/elf" "$R/out/log" "$R/src"
export BUILD_ID="${BUILD_ID:-$(date +%m%d-%H%M)}"
copy() { # a private copy, without the build products inside it
    [ -d "$R/src/$2" ] && return; /bin/cp -cR "$1" "$R/src/$2"
    (cd "$R/src/$2" && rm -rf build-3ds picaGL/build port/build-3ds n3ds/out; case $2 in ctrquake|quake2|ship3out) rm -rf build;; esac); }
# interpreter builds need no translated code: an empty file satisfies the check, and nothing of a ROM can get in
nogen() { rm -rf "$R/src/$1/build/gen"; mkdir -p "$R/src/$1/build/gen/$2"; : > "$R/src/$1/build/gen/$2/rc_main.c"; }
modern() { TC=$("$R/toolchain.sh" "$1" modern "${2:-}") || exit 1; export DEVKITPRO="$TC" DEVKITARM="$TC/devkitARM" CTRULIB="$TC/libctru"; export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"; }
arcade() { # game dir-in-src build-name out-name env...
    local g=$1 d=$2 b=$3 o=$4; shift 4; modern $g c3d; cd "$R/src/$d"; env "$@" bash n3ds/build.sh $b; cp n3ds/out/$o.elf "$R/out/elf/$g.elf"; }
one() ( set -e; g=$1; rm -f "$R/out/elf/$g.elf"
  case $g in
    ctrquake) copy $C/ctrQuake ctrquake; modern $g; cd "$R/src/ctrquake"; rm -f *.elf; make -C picaGL -j$JOBS; make -j$JOBS; cp ctrQuake.elf "$R/out/elf/$g.elf";;
    quake2) copy $C/Quake2CTR quake2; modern $g; cd "$R/src/quake2"; rm -f *.elf; make -j$JOBS; cp Quake2CTR.elf "$R/out/elf/$g.elf";;
    wipeout) copy $C/wipeout wipeout; modern $g c3d; cd "$R/src/wipeout"; rm -f *.elf; make -f Makefile.3ds -j$JOBS; cp wipeout.elf "$R/out/elf/$g.elf";;
    wipeoutxl) copy $C/wipeout-xl wipeoutxl; modern $g c3d; cd "$R/src/wipeoutxl"; rm -f *.elf; make -f Makefile.3ds -j$JOBS; cp wipeoutxl.elf "$R/out/elf/$g.elf";;
    ship3out) copy $C/ship3out ship3out; modern $g c3d; cd "$R/src/ship3out"; bash tools/n3ds/build.sh; cp build/3ds/ship3out.elf "$R/out/elf/$g.elf";;
    roadrash) copy $P/RoadRashJailbreak-3DS/src roadrash; modern $g c3d; cd "$R/src/roadrash"; bash port/3ds/build.sh; cp port/build-3ds/rrj.elf "$R/out/elf/$g.elf";;
    duke3d) copy $P/Duke3D-3DS-Stereo/NBlood duke3d; export PATH="$P/Duke3D-3DS-Stereo/bin:$PATH"; modern $g c3d; cd "$R/src/duke3d"; sh tools/3ds/build.sh; cp eduke32.elf "$R/out/elf/$g.elf";;
    crispydoom) copy $P/CrispyDoom-3DS-Stereo/crispy-doom crispydoom; export PATH="$P/CrispyDoom-3DS-Stereo/bin:$PATH"; modern $g
        [ -L "$TC/portlibs" ] && { rm "$TC/portlibs"; /bin/cp -cR /opt/devkitpro/portlibs "$TC/portlibs"; }
        cd "$R/src/crispydoom"; rm -rf build-3ds; SP="$TC/devkitARM/arm-none-eabi/lib/3dsx.specs"
        cp "$SP" "$TC/o3.specs"; cp /opt/devkitpro/devkitARM-r16-backup/arm-none-eabi/lib/3dsx.specs "$SP"   # (CMake's test programs have no use for the logger)
        cp -R deps-3ds/include deps-3ds/lib "$DEVKITPRO/portlibs/3ds/"
        cmake -S . -B build-3ds -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/3DS.cmake" -DCMAKE_BUILD_TYPE=Release -DENABLE_SDL2_NET=OFF
        cp "$TC/o3.specs" "$SP"; cmake --build build-3ds -j$JOBS --target crispy-doom_3dsx; cp build-3ds/src/crispy-doom.elf "$R/out/elf/$g.elf";;
    descent1|descent2) n=${g#descent}; [ -d "$R/src/dxx" ] || git clone -q "$C/DXX-3DS" "$R/src/dxx"
        cd "$R/src/dxx"; [ -f 3ds/ci/prefix/lib/libctru.a ] || (unset DEVKITPRO DEVKITARM CTRULIB; bash 3ds/ci/build-deps.sh)
        TC=$("$R/toolchain.sh" $g r55 c3d "$R/src/dxx/3ds/ci/prefix"); export DEVKITPRO="$TC"
        bash 3ds/ci/build.sh "$R/out/dxx-$n"; cp "$R/out/dxx-$n/d${n}x-3ds.elf" "$R/out/elf/$g.elf";;
    spacegun|bshark|othunder) copy $P/ArcadeRelease-Study/$g $g; b=$g; [ $g = bshark ] && b=bsharkj; nogen $g $b; arcade $g $g $b $b-interp-fast INTERP=1 FAST=1;;
    chasehq|sci) copy $P/ArcadeRelease-Study/taitoz $g; nogen $g $g; arcade $g $g $g $g-interp-fast INTERP=1 FAST=1;;
    # no game code: interpreters, and R4 translates the player's own disc at every start
    nightstr) copy $P/ArcadeRelease-Study/taitoz $g-i; nogen $g-i $g; arcade $g $g-i $g $g-interp-fast INTERP=1 FAST=1;;
    aquajack) if [ ! -d "$R/src/$g-i" ]; then copy $P/ArcadeRelease-Study/aquajack $g-i; python3 "$R/tools/patch_interp.py" "$R/src/$g-i"; fi; nogen $g-i $g; arcade $g $g-i $g $g-interp-fast INTERP=1 FAST=1;;
    superchase) if [ ! -d "$R/src/$g-i" ]; then copy $P/SuperChase-3DS $g-i; python3 "$R/tools/patch_superchase.py" "$R/src/$g-i"; fi; rm -rf "$R/src/$g-i/build/gen"; arcade $g $g-i "" superchase;;
    sgunner|sgunner2|burnforc|luckywld) copy $C/namco-s2 namco; rm -rf "$R"/src/namco/build/gen*; arcade $g namco $g $g-interp INTERP=1;;
    r4) if [ ! -d "$R/src/r4-disc" ]; then git clone -q $P/RR4-3DS-OnConsole "$R/src/r4-disc"; (cd "$R/src/r4-disc"; git -c url."git@github.com:".insteadOf="https://github.com/" submodule update --init -q || git submodule update --init -q); fi
        modern $g c3d; cd "$R/src/r4-disc"; rm -f *.elf; make -f Makefile.3ds -j$JOBS; cp r4native.elf "$R/out/elf/$g.elf";;
    *) echo "unknown $g"; exit 1;;
  esac )
build() { g=$1
    one $g > "$R/out/log/$g.log" 2>&1
    if [ -f "$R/out/elf/$g.elf" ] && /opt/devkitpro/devkitARM-r16-backup/bin/arm-none-eabi-nm "$R/out/elf/$g.elf" | grep -c " __wrap_main$" >/dev/null; then echo "OK   $g"; else echo "FAIL $g"; tail -6 "$R/out/log/$g.log"; fi
}; for g in "$@"; do while [ "$(jobs -rp | wc -l)" -ge "${PARALLEL:-3}" ]; do sleep 0.3; done; build "$g" & done; wait
