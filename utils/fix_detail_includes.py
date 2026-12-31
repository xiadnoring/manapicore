#!/usr/bin/env python3
"""Fix internal (src/detail) includes that were wrongly rewritten to <manapicore/...>."""
import os, re, subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
COLLIDING = {"ManapiUtils.hpp", "ManapiDebug.hpp"}

def originals():
    """files that included internal headers via include/ path at HEAD"""
    out = subprocess.run(["git", "-C", ROOT, "grep", "-l", "'\"\\./include/\\|\"\"\"../include/"],
                         capture_output=True, text=True)
    return set()

def head_has_internal(path, name):
    try:
        txt = subprocess.run(["git", "-C", ROOT, "show", f"HEAD:{path}"],
                             capture_output=True, text=True, check=True).stdout
    except subprocess.CalledProcessError:
        return set(), False
    hits = set()
    for m in re.finditer(r'#\s*include\s*"\.*/*include/' + re.escape(name) + '"', txt):
        hits.add(m.group(0))
    pub = re.search(r'#\s*include\s*"(?:\./)*' + re.escape(name) + '"', txt)
    return hits, bool(pub)

changed = 0
for dirpath, dirnames, filenames in os.walk(os.path.join(ROOT, "src")):
    for fn in filenames:
        if not fn.endswith((".cpp", ".hpp", ".ipp")):
            continue
        p = os.path.join(dirpath, fn)
        rel = os.path.relpath(p, ROOT)
        with open(p, encoding="utf-8", errors="replace") as f:
            text = f.read()
        orig = text
        for name in COLLIDING:
            internal, had_pub = head_has_internal(rel, name)
            if not internal:
                continue
            depth = rel.count("/")
            up = "../" * depth
            new_inc = f'#include "{up}detail/{name}"'
            lines = text.split("\n")
            idxs = [i for i, l in enumerate(lines) if l.strip() == f"#include <manapicore/{'log/' if name=='ManapiDebug.hpp' else ''}{name}>"]
            if not idxs:
                continue
            if had_pub and len(idxs) > 1:
                # first stays public, rest become internal
                for i in idxs[1:]:
                    lines[i] = new_inc
            elif had_pub and len(idxs) == 1:
                # had both but merged into one line: keep public AND add internal
                lines[idxs[0]] = lines[idxs[0]] + "\n" + new_inc
            else:
                # only internal existed
                lines[idxs[0]] = new_inc
            text = "\n".join(lines)
        if text != orig:
            with open(p, "w", encoding="utf-8") as f:
                f.write(text)
            changed += 1
print(f"fixed {changed} files")
