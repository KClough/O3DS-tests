# Super Chase without translated game code: no SC_RECOMP, no build/gen files; the 68000s and the 68EC020 are interpreted
import sys
p=sys.argv[1]+'/n3ds/build.sh'; s=open(p).read()
for a,b in ((' -DSC_RECOMP',''),('[ -f build/gen/rc_main.c ] || { echo "first: build/gen/rc_*.c (see README)"; exit 1; }\n',''),('$CORE build/gen/rc_main.c;','$CORE;'),('$CORE build/gen/rc_sub.c build/gen/rc_snd.c;','$CORE;')):
    assert s.count(a)==1,a; s=s.replace(a,b)
open(p,'w').write(s)
