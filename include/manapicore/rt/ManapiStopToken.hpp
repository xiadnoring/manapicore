#pragma once

#include <manapicore/ManapiUtils.hpp>

#include <functional>

namespace manapi {
    enum stop_token_flags {
        STOP_TOKEN_FLAG_IMMEDIATELY_CALL = 1<<0
    };
    class stop_token {
    public:
        struct data_t;

        stop_token ( std::move_only_function<void()> fin_cb, int flags = 0 );

        stop_token ();

        ~stop_token ();

        stop_token (stop_token &&n) MANAPICORE_NOEXCEPT;

        stop_token &operator= (stop_token &&n) MANAPICORE_NOEXCEPT;

        stop_token (const stop_token &n) MANAPICORE_NOEXCEPT;

        stop_token &operator= (const stop_token &n) MANAPICORE_NOEXCEPT;

        stop_token* next ( const manapi::stop_token &token ) MANAPICORE_NOEXCEPT;

        int ref () MANAPICORE_NOEXCEPT;

        void unref () MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD std::size_t count () const MANAPICORE_NOEXCEPT;

        void reset () MANAPICORE_NOEXCEPT;

        void clear () MANAPICORE_NOEXCEPT;

        operator bool () const MANAPICORE_NOEXCEPT;
    private:
        data_t *m_data;
    };
}