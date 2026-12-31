#!/usr/bin/env python3
"""Fix -Werror=redundant-move at exact compiler-reported locations."""
import re, subprocess, sys

LOG = "/tmp/build.log"
t = open(LOG, encoding="utf-8", errors="replace").read()
locs = set()
for m in re.finditer(r'^(/[^:]+):(\d+):\d+: ошибка: redundant move', t, re.M):
    locs.add((m.group(1), int(m.group(2))))
for m in re.finditer(r'^(/[^:]+):(\d+):\d+: error: redundant move', t, re.M):
    locs.add((m.group(1), int(m.group(2))))

by_file = {}
for f, l in locs:
    by_file.setdefault(f, []).append(l)

total = 0
for f, lns in by_file.items():
    lines = open(f).readlines()
    for l in sorted(lns, reverse=True):
        line = lines[l - 1]
        new = re.sub(r'return\s+std::move\(([^;]+)\)\s*;', r'return \1;', line)
        if new != line:
            lines[l - 1] = new
            total += 1
        else:
            print("SKIP (no pattern):", f, l, line.strip())
    open(f, "w").writelines(lines)
print(f"fixed {total} redundant moves in {len(by_file)} files")
