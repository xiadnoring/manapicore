#!/usr/bin/env python3
import re

def sub1(path, old, new):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, 1)
    open(path, 'w').write(t)
    print('ok', path)

sub1('src/json/ManapiJson.cpp',
     'static void manapi__json_parse(int &m_type, manapi::json::data_t &m_data, std::size_t num) {',
     '[[maybe_unused]] static void manapi__json_parse(int &m_type, manapi::json::data_t &m_data, std::size_t num) {')
sub1('src/fs/ManapiFilesystem.cpp',
     '+[](std::shared_ptr<manapi::ev::fs> w, manapi__fs_resolve resolve, void *source) mutable',
     '+[](std::shared_ptr<manapi::ev::fs> w, manapi__fs_resolve resolve, void *) mutable')
sub1('src/fs/ManapiFilesystem.cpp',
     '[] (ev::stat_t *st) -> void { }, std::move(cancellation));',
     '[] (ev::stat_t *) -> void { }, std::move(cancellation));')
# VLA -> heap string (same logic, no stack overflow risk, -Werror=vla clean)
sub1('src/fs/ManapiFilesystem.cpp',
     '''    auto const c_size = path.size();
#ifdef _MSC_VER
    char *c = static_cast<char*>(alloca(c_size));
#else
    char c[c_size];
#endif
    memcpy (c, path.data(), c_size);''',
     '''    auto const c_size = path.size();
    std::string c (c_size, '\\0');
    memcpy (c.data(), path.data(), c_size);''')
sub1('src/fs/ManapiFilesystem.cpp',
     'manapi__fs_path_append(path, std::string_view(c, c_size), true, root);',
     'manapi__fs_path_append(path, std::string_view(c.data(), c_size), true, root);')

# VLA in fs (known bug OVERFLOW-002 sibling): replace alloca/VLA with fixed buffer path
t = open('src/fs/ManapiFilesystem.cpp').read()
m = re.search(r'#ifdef _MSC_VER\n(.*?)#else\n    char c\[c_size\];\n#endif', t, re.S)
print('vla block found:', bool(m))
print('ALL PATCHED')
