#!/usr/bin/env bash
# toolchain.sh <game> <modern|r55> [c3d] [libctru prefix]
# Makes tc/<game>/: a devkitPro root of links whose devkitARM adds the logger to every 3DS program it links. Prints the path.
set -euo pipefail
R="$(cd "$(dirname "$0")" && pwd)"; G=$1; KIND=$2; C3D=${3:-}; LIB=${4:-/opt/devkitpro/libctru}
[ "$KIND" = r55 ] && SRC=/opt/devkitpro/devkitARM || SRC=/opt/devkitpro/devkitARM-r16-backup
T="$R/tc/$G"; mkdir -p "$T"
for d in /opt/devkitpro/*; do b=$(basename "$d"); case $b in devkitARM*) ;; *) [ -e "$T/$b" ] || ln -s "$d" "$T/$b";; esac; done
[ -d "$T/devkitARM" ] || /bin/cp -cR "$SRC/" "$T/devkitARM"
cp "$SRC/arm-none-eabi/lib/3dsx.specs" "$T/devkitARM/arm-none-eabi/lib/3dsx.specs"
CC="$T/devkitARM/bin/arm-none-eabi-gcc"; A="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mword-relocations -ffunction-sections -O2 -g -Wall -D__3DS__ -D_3DS -DARM11 -I$LIB/include -I$R/games/$G"
[ "$KIND" = r55 ] && A="$A -DO3_OLD_CTRU"
[ -n "${O3_MENUTEST:-}" ] && A="$A -DO3_MENUTEST"
[ -n "${O3_TRAP:-}" ] && A="$A -fsanitize=null,alignment -fsanitize-undefined-trap-on-error"
OBJ="$T/o3log.o"; $CC $A -DO3_BUILD="\"${BUILD_ID:-$(date +%m%d-%H%M)}\"" -c "$R/logger/o3log.c" -o "$OBJ"
[ -n "$C3D" ] && [ "$C3D" != - ] && { $CC $A -c "$R/logger/o3c3d.c" -o "$T/o3c3d.o"; OBJ="$OBJ $T/o3c3d.o"; }
W=""; for s in main threadCreate APT_CheckNew3DS APT_SetAppCpuTimeLimit osSetSpeedupEnable gspPresentBuffer gspWaitForEvent gxCmdQueueWait fopen malloc calloc realloc memalign linearAlloc linearMemAlign vramAlloc vramMemAlign ndspInit CFGU_GetSystemModel svcBreak; do W="$W --wrap=$s"; done
perl -0pi -e 's/(\*link:\n[^\n]*)/$1'"$W"'/; s#(\*startfile:\n[^\n]*)#$1 '"$OBJ"'#' "$T/devkitARM/arm-none-eabi/lib/3dsx.specs"
echo "$T"
