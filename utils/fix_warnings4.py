#!/usr/bin/env python3

def sub1(path, old, new, count=1):
    t = open(path).read()
    assert old in t, (path, old[:70])
    t = t.replace(old, new, count)
    open(path, 'w').write(t)
    print('ok', path)

P = 'src/json/ManapiJsonBuilder.cpp'
sub1(P, 'static manapi::json_error::status json_report_error (::json_report_errors z, std::string_view n, std::size_t posj, manapi::json_builder::data_t *data) {',
        'static manapi::json_error::status json_report_error (::json_report_errors z, std::string_view, std::size_t, manapi::json_builder::data_t *data) {')
sub1(P, 'static bool json_builder_check_max_mean(manapi::json_builder::data_t *data, manapi::json_error::status *st) {',
        '[[maybe_unused]] static bool json_builder_check_max_mean(manapi::json_builder::data_t *data, manapi::json_error::status *st) {')
sub1(P, '''                auto res = std::move(this->m_data->st);
                this->clear();
                return std::move(res);''',
        '''                auto res = std::move(this->m_data->st);
                this->clear();
                return res;''')
sub1(P, '''                auto const indx = this->m_data->i;
                this->clear();''',
        '''                this->clear();''')
sub1(P, '''            result = std::move(this->m_data->object);
            this->clear();
        }

        return std::move(result);''',
        '''            result = std::move(this->m_data->object);
            this->clear();
        }

        return result;''')
print('DONE')
