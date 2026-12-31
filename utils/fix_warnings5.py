#!/usr/bin/env python3

def sub1(path, old, new, count=1):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, count)
    open(path, 'w').write(t)
    print('ok', path)

P = 'src/json/ManapiJsonBuilder.cpp'
# uint8_t i < 256 is always true -> use int loop var
sub1(P, 'for (uint8_t i = 0; i < (uint8_t)256; i++) {\n        if ((i & 0x80) == 0)',
        'for (int i = 0; i < 256; i++) {\n        if ((i & 0x80) == 0)')
sub1(P, 'for (uint8_t i = 0; i < (uint8_t)256; i++) tbl[i] = 0xFF; // invalid',
        'for (int i = 0; i < 256; i++) tbl[i] = 0xFF; // invalid')
sub1(P, 'static bool json_builder_check_min_mean(manapi::json_builder::data_t *data, manapi::json_error::status *st) {',
        '[[maybe_unused]] static bool json_builder_check_min_mean(manapi::json_builder::data_t *data, manapi::json_error::status *st) {')

F = 'src/ManapiFetch.cpp'
sub1(F, 'static manapi::future<> manapi__curl_recv_handler__async (std::shared_ptr<manapi::io::http_client> parent, manapi::io::http_client::data_t * m_data, bool finish) {',
        'static manapi::future<> manapi__curl_recv_handler__async (std::shared_ptr<manapi::io::http_client>, manapi::io::http_client::data_t * m_data, bool finish) {')
sub1(F, 'static int manapi__curl_send_formdata_cb_seek (void *userp, curl_off_t offset, int origin) {',
        'static int manapi__curl_send_formdata_cb_seek (void *, curl_off_t, int) {')
print('DONE')
