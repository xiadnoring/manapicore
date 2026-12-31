#pragma once

#include <atomic>
#include <queue>
#include <utility>

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/rt/ManapiBeforeDelete.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/rt/ManapiCancelToken.hpp>

namespace manapi::rt {
    class tmutex {
        struct tmutex_promise;
    public:
        tmutex ();

        manapi::future<void> lock ();

        /**
         * lock with cancellation token
         * @return true if it was locked, otherwise, it returns false
         */
        manapi::future<bool> lock(cancel_token cancellation);

        bool try_to_lock ();

        void unlock ();

        future<sbefore_delete> lock_guard ();

        /**
         * lock with cancellation token
         * @return sbefore_delete if it was locked, otherwise, it returns CANCELLED error
         */
        future<manapi::status_or<sbefore_delete>> lock_guard (manapi::cancel_token cancellation);

        ~tmutex ();
    private:
        std::mutex m_mx;

        bool m_locked;

        std::vector <tmutex_promise*> m_waiters;
    };
}