#!/usr/bin/env bash
# cia.sh <game>...   out/elf/<game>.elf -> out/cia/<game>-o3ds.cia, with title IDs 0xF7E50 and up (never those of the real ports)
set -euo pipefail
R="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$R/out/cia" "$R/out/cxi"
ids=(ctrquake quake2 wipeout wipeoutxl ship3out roadrash duke3d descent1 descent2 crispydoom spacegun bshark othunder chasehq sci nightstr aquajack superchase sgunner sgunner2 burnforc luckywld srally r4 omegaboost)
for g in "$@"; do
    n=-1; for i in "${!ids[@]}"; do [ "${ids[$i]}" = "$g" ] && n=$i; done; [ $n -ge 0 ] || { echo "unknown $g"; exit 1; }
    t=$(sed -n 's/^#define O3_TITLE "\(.*\)"/\1/p' "$R/games/$g/game.h"); W=$(mktemp -d); RSF="$R/tools/o3ds.rsf"; [ $g = r4 ] && RSF="$R/tools/o3ds-r4.rsf"
    "$R/tools/.venv/bin/python" "$R/tools/art.py" "$t" $W/i.png $W/b.png $W/s.wav
    bannertool makebanner -i $W/b.png -a $W/s.wav -o $W/b.bnr >/dev/null
    bannertool makesmdh -s "$t O3DS test" -l "$t - Old 3DS test build" -p "test build" -i $W/i.png -o $W/i.icn >/dev/null
    E=$W/g.elf; cp "$R/out/elf/$g.elf" $E; /opt/devkitpro/devkitARM-r16-backup/bin/arm-none-eabi-strip -g $E   # (no folder names of this computer; same length)
    H="$HOME" B="$(basename "$(dirname "$R")")" LC_ALL=C perl -pi -e 'BEGIN { sub pad { my ($t, $n) = @_; substr($t . "_" x $n, 0, $n) } } s#\Q$ENV{H}\E#pad("/build", length $&)#ge; s#\Q$ENV{B}\E#pad("src", length $&)#ge' $E
    makerom -f cia -o "$R/out/cia/$g-o3ds.cia" -elf $E -rsf "$RSF" -DAPP_TITLE="$t" -DAPP_CODE="CTR-P-OT$(printf %02d $n)" -DAPP_ID=$(printf 0x%X $((0xF7E50 + n))) \
        -icon $W/i.icn -banner $W/b.bnr -exefslogo -target t
    makerom -f ncch -o "$R/out/cxi/$g.cxi" -elf $E -rsf "$RSF" -DAPP_TITLE="$t" -DAPP_CODE="CTR-P-OT$(printf %02d $n)" -DAPP_ID=$(printf 0x%X $((0xF7E50 + n))) -icon $W/i.icn -banner $W/b.bnr -exefslogo -target t
    rm -rf $W; ls -l "$R/out/cia/$g-o3ds.cia" | awk '{print $5, $9}'
done
