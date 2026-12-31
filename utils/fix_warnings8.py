#!/usr/bin/env python3

def sub1(path, old, new, count=1):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, count)
    open(path, 'w').write(t)
    print('ok')

P = 'src/ManapiEventLoop.cpp'
sub1(P, 'manapi::event_loop::handle_curl_open_socket(void *cbp, int, void *) {',
        'manapi::event_loop::handle_curl_open_socket(void *cbp, int, void *addr) {')
sub1(P, '''manapi::socket_t manapi::event_loop::handle_curl_open_socket(void *cbp, int, void *addr) {
    auto data = static_cast<event_loop *>(cbp);

    manapi::socket_t fd;''',
     '''manapi::socket_t manapi::event_loop::handle_curl_open_socket(void *cbp, int, void *addr) {
    manapi::socket_t fd;''')
sub1(P, '[ev = ev.get()] (const ev::shared_idle &w) mutable',
        '[ev = ev.get()] (const ev::shared_idle &) mutable', count=2)
sub1(P, '[ev = ev.get()] (const ev::shared_prepare &w) mutable',
        '[ev = ev.get()] (const ev::shared_prepare &) mutable')
sub1(P, '[ev = ev.get()](manapi::timer t) {',
        '[ev = ev.get()](manapi::timer) {')
sub1(P, 'static void manapi__handle_curl_exec_connections(manapi::ev::internal::curl_watcher_t*)',
        '[[maybe_unused]] static void manapi__handle_curl_exec_connections(manapi::ev::internal::curl_watcher_t*)')
print('DONE')

