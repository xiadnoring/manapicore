#pragma once

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/rt/ManapiCancelToken.hpp>

namespace manapi::rt {
    class delay {
    public:
        delay (std::size_t ms, manapi::cancel_token cancellation = nullptr)  {
            if (cancellation) this->m_token = std::move(cancellation);
            else this->m_token = manapi::cancel_token();

            this->m_token.timeout(ms);
        }
        ~delay() = default;

        MANAPICORE_NODISCARD bool await_ready () const {
            return false;
        }

        void await_suspend (std::coroutine_handle<> handle) {
            this->m_token.cancel_callback(
                [handle] () mutable -> void { rt::coro_resume(handle); });
        }

        void await_resume () const {}
    private:
        manapi::cancel_token m_token;
    };
}