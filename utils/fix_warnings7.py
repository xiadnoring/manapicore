#!/usr/bin/env python3

def sub1(path, old, new, count=1):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, count)
    open(path, 'w').write(t)
    print('ok', path)

# ljust ignores 'c' (BUG-005) -> param unused for now; keep name documented
sub1('src/ManapiString.cpp',
     '[[maybe_unused]] void manapi::text::ljust (std::string &str, size_t size, char c) {\n    if (str.size() >= size) return;',
     '[[maybe_unused]] void manapi::text::ljust (std::string &str, size_t size, char) {\n    if (str.size() >= size) return;')

T = 'src/ManapiTimerPool.cpp'
sub1(T, '''        auto res = tpool->again_timer(std::move(data));
        if (!res)
            return std::move(res);''',
     '''        auto res = tpool->again_timer(std::move(data));
        if (!res)
            return res;''')
sub1(T, '''        auto d = std::make_shared<timer_pool>();
        d->m_data = std::make_shared<data_t>(sorted_storage(), 0, nullptr);
        return std::move(d);''',
     '''        auto d = std::make_shared<timer_pool>();
        d->m_data = std::make_shared<data_t>(sorted_storage(), 0, nullptr);
        return d;''')
sub1(T, '''        auto result = ::timerpool__init_timer(this->m_data);
        if (!result) {
            return std::move(result);''',
     '''        auto result = ::timerpool__init_timer(this->m_data);
        if (!result) {
            return result;''')
print('DONE')
