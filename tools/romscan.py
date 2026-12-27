# romscan.py <elf> <rom zip>...   how many 16-byte pieces of the ROMs (not mostly one value) are in the program?
import sys, zipfile
e = open(sys.argv[1], 'rb').read(); have = {e[i:i+16] for i in range(0, len(e)-15)}
n = hit = 0; ex = []
for z in sys.argv[2:]:
    zf = zipfile.ZipFile(z)
    for f in zf.namelist():
        b = zf.read(f)
        for i in range(0, len(b)-15, 8):
            p = b[i:i+16]
            if len(set(p)) >= 6:
                n += 1
                if p in have: hit += 1; ex.append((f, hex(i)))
print(sys.argv[1].split('/')[-1], n, 'pieces,', hit, 'found', ex[:4])
