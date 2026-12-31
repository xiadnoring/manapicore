#pragma once

#include <string>
#include <set>

#include <manapicore/ManapiErrors.hpp>
#include <manapicore/log/ManapiDebug.hpp>
#include <manapicore/ManapiUtils.hpp>

namespace manapi::encoding {
    void encode_url(std::string &dest, std::string_view str);

    std::string encode_url(std::string_view str);

    void decode_url(std::string &dest, std::string_view str);

    std::string decode_url(std::string_view str);

    bool url_allowed_symbol(char c);
}