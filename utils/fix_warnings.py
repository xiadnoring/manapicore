#!/usr/bin/env python3
import sys

def patch_line(path, lineno, old, new):
    lines = open(path).readlines()
    assert old in lines[lineno - 1], (path, lineno, lines[lineno - 1][:80])
    lines[lineno - 1] = lines[lineno - 1].replace(old, new)
    open(path, 'w').writelines(lines)
    print('ok', path, lineno)

patch_line('include/manapicore/io/ManapiFilesystem.hpp', 165, 'return std::move(path);', 'return path;')
patch_line('src/compress/ManapiCompress.cpp', 706, 'manapi::cancel_token) {', 'manapi::cancel_token token) {')
patch_line('src/compress/ManapiCompress.cpp', 651, '&is_cancelled', '&')
patch_line('src/compress/ManapiCompress.cpp', 713, '&is_cancelled', '&')
patch_line('src/json/ManapiJson.cpp', 260, 'static void manapi__json_parse', '[[maybe_unused]] static void manapi__json_parse')
patch_line('src/fs/ManapiFilesystem.cpp', 142, 'void *source,', 'void *,')
patch_line('src/fs/ManapiFilesystem.cpp', 151, 'void *source)', 'void *)')

lines = open('src/ManapiThreadPool.cpp').readlines()
done = False
for i, l in enumerate(lines):
    if 'TASK_TYPE_FUNC:' in l:
        j = i
        while 'break;' not in lines[j]:
            j += 1
        if lines[j + 1].strip() == '}':
            lines.insert(j + 1, '            case TASK_TYPE_HANDLE:\n                break;\n')
            print('ok switch case inserted')
            done = True
        break
assert done
open('src/ManapiThreadPool.cpp', 'w').writelines(lines)
print('ALL PATCHED')
