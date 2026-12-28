#!/usr/bin/env python3
"""Works out the sum of every name again. Standard library only."""
import re
import sys
import zlib

bad = 0
rows = re.findall(r"^#define (NAME_\w+)\s+0x([0-9A-F]{8})u\s+// (.+)$", open("game/names.h").read(), re.M)
for name, number, spelling in rows:
    if zlib.crc32(spelling.encode()) != int(number, 16):
        print("%s is not the sum of %s" % (number, spelling))
        bad += 1
print("%d names, %d wrong" % (len(rows), bad))
sys.exit(bad or not rows)
