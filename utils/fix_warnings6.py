#!/usr/bin/env python3

def sub1(path, old, new, count=1):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, count)
    open(path, 'w').write(t)
    print('ok', path)

sub1('src/ManapiErrors.cpp', '''vsnprintf(message.data(), message.size() + 1, data, args);

        return std::move(message);''',
     '''vsnprintf(message.data(), message.size() + 1, data, args);

        return message;''')
sub1('src/ManapiErrors.cpp',
     'void manapi::debug::flogit(log_level type, const char *file, const char *func, int line, const char *name, int level, const char *fmt,...) MANAPICORE_NOEXCEPT {',
     'void manapi::debug::flogit(log_level type, const char *file, const char *func, int line, const char *name, int, const char *fmt,...) MANAPICORE_NOEXCEPT {')
sub1('src/ManapiFetch.cpp',
     'static void manapi__curl_send_formdata_cb_free (void *userp) {',
     'static void manapi__curl_send_formdata_cb_free (void *) {')
sub1('src/ManapiFetch.cpp',
     'static void manapi__fetch_cleanup(manapi::io::http_client *p, manapi::io::http_client::data_t *data) {',
     'static void manapi__fetch_cleanup(manapi::io::http_client *, manapi::io::http_client::data_t *data) {')
sub1('src/ManapiTimerPool.cpp',
     '[data](const std::shared_ptr<manapi::ev::timer> &w)\n                                -> void {',
     '[data](const std::shared_ptr<manapi::ev::timer> &)\n                                -> void {')
sub1('src/ManapiTimerPool.cpp',
     'if (auto rhs = data->timer->start(0, 1)) {',
     'if (data->timer->start(0, 1)) {')
print('DONE')
