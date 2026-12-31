/**
 * @file ManapiUtils.hpp
 * @brief Provides compilation and definition options
 *
 * @author Timur Zajnullin
 */

#pragma once

#include <string>
#include <string_view>

#define MANAPICORE_NOEXCEPT noexcept(true)
#define MANAPICORE_NODISCARD [[nodiscard]]
#ifdef _WIN32
#else
#endif
#define MANAPICORE_SINCE_AT_CUSTOM(major1, minor1, patch1, major2, minor2, patch2) ((major1) > (major2) || ((major1)==(major2)&&((minor1) > (minor2) || ((minor1)==(minor2) && (patch1)>=(patch2)))))

#include "ManapiParams.hpp"
#include <manapicore/num/ManapiInt.hpp>
#ifdef _WIN32
#   define NOMINMAX
#   define WIN32_LEAN_AND_MEAN
#   include <windows.h>
#   include <processthreadsapi.h>
#endif

namespace manapi {
    struct text_hash
    {
        using hash_type = std::hash<std::string_view>;
        using is_transparent = void;

        std::size_t operator()(const char* str) const;
        std::size_t operator()(std::string_view str) const;
        std::size_t operator()(std::string const& str) const;
    };
}