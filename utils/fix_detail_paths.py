#!/usr/bin/env python3
"""Normalize src/detail include paths (relative depth) and stray quotes."""
import os, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")

changed = 0
for dirpath, dirnames, filenames in os.walk(SRC):
    for fn in filenames:
        if not fn.endswith((".cpp", ".hpp", ".ipp")):
            continue
        p = os.path.join(dirpath, fn)
        with open(p, encoding="utf-8", errors="replace") as f:
            text = f.read()
        orig = text
        # stray quote after >
        text = text.replace('hpp">', "hpp>")
        # normalize: strip any leading ../ from detail includes, then re-add correct depth
        rel_dir = os.path.relpath(dirpath, SRC)
        depth = 0 if rel_dir == "." else rel_dir.count(os.sep) + 1
        up = "../" * depth
        def repl(m):
            return f'#include "{up}detail/{m.group(1)}"'
        text = re.sub(r'#include "(?:\.\./)*detail/([^"]+)"', repl, text)
        if text != orig:
            with open(p, "w", encoding="utf-8") as f:
                f.write(text)
            changed += 1
print(f"normalized {changed} files")
