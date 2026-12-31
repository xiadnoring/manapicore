#!/usr/bin/env python3

def sub1(path, old, new):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, 1)
    open(path, 'w').write(t)
    print('ok', path)

sub1('src/json/ManapiJsonMask.cpp',
     'manapi::json_error::status::status(const status &err) {',
     'manapi::json_error::status::status(const status &err) : manapi::status (err) {')
sub1('src/json/ManapiJsonMask.cpp',
     'std::size_t manapi::json_source::dump_size(manapi::json_dump_buffer *p, manapi::json_dump_data_t *data) const {',
     'std::size_t manapi::json_source::dump_size(manapi::json_dump_buffer *, manapi::json_dump_data_t *) const {')
sub1('src/json/ManapiJsonMask.cpp',
     'void manapi::json_source::dump(manapi::json_dump_buffer *p, manapi::json_dump_data_t *data) const {',
     'void manapi::json_source::dump(manapi::json_dump_buffer *p, manapi::json_dump_data_t *) const {')
sub1('src/json/ManapiJsonMask.cpp',
     'static manapi::json_error::status json_mask_valid_val (int flags, const manapi::json &z,',
     'static manapi::json_error::status json_mask_valid_val (int, const manapi::json &z,')
sub1('src/ManapiFetch.cpp',
     'manapi__curl_write_handler__async (std::shared_ptr<manapi::io::http_client> parent, manapi::io::http_client::data_t *m_data, bool finish) {',
     'manapi__curl_write_handler__async (std::shared_ptr<manapi::io::http_client>, manapi::io::http_client::data_t *m_data, bool finish) {')
print('DONE')
