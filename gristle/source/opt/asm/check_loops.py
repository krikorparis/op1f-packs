# check_loops.py <objdump -d text>: every LSETUP's end after its start (the assembler wraps a too-far end silently)
import sys, re
bad = 0; n = 0
for l in open(sys.argv[1]):
    m = re.search(r"^\s*([0-9a-f]+):.*LSETUP\s*\(0x([0-9a-f]+)[^,]*,\s*0x([0-9a-f]+)", l)
    if m:
        n += 1; at, b, en = (int(x, 16) for x in m.groups())
        if not (at < b <= en and b - at <= 30 and en - at <= 2046): bad += 1; print("BAD LOOP:", l.strip())
print("loops: %d, bad: %d" % (n, bad)); sys.exit(1 if bad or n == 0 else 0)
