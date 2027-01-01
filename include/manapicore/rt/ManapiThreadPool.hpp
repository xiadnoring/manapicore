#pragma once

#include <iostream>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <coroutine>

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/ManapiTime.hpp>
#include <manapicore/rt/ManapiFunction.hpp>
#include <manapicore/rt/ManapiChain.hpp>
#include <manapicore/log/ManapiLogger.hpp>

namespace manapi {
    enum task_types {
        TASK_TYPE_FUNC = 0,
        TASK_TYPE_HANDLE
    };

    class worker_pool {
    public:
        struct data_t;

        class worker_thread {
            friend class worker_pool;
        public:
            worker_thread ();

            MANAPICORE_NODISCARD std::size_t tasks_size() const MANAPICORE_NOEXCEPT;

            void append_task (std::move_only_function<void()>&& cb);

            void release_task (std::move_only_function<void()>&& cb) MANAPICORE_NOEXCEPT;
        private:
            worker_pool::data_t *m_p;
            std::size_t m_indx;

            worker_thread (worker_pool::data_t *p, std::size_t indx);
        };

        worker_pool(std::size_t thread_num);

        ~worker_pool();

        void clear();

        void join() MANAPICORE_NOEXCEPT;

        void for_all_threads ( std::move_only_function<void(worker_thread *)> &&cb);

        void stop () MANAPICORE_NOEXCEPT;

        void notify_all () MANAPICORE_NOEXCEPT;

        void start ();

        MANAPICORE_NODISCARD std::size_t size() const MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD std::size_t tasks_size() const MANAPICORE_NOEXCEPT;

        void append_task (std::move_only_function<void()>&& cb);

        void reserve_tasks(manapi::task_types type, std::size_t sz);

        void release_task (std::move_only_function<void()>&& cb) MANAPICORE_NOEXCEPT;

        void task ();
    private:
        std::unique_ptr<data_t> m_data;
    };

    class event_task_pool {
    public:
        struct data_t;

        event_task_pool ();

        ~event_task_pool ();

        MANAPICORE_NODISCARD std::size_t tasks_size() const MANAPICORE_NOEXCEPT;

        void reserve_tasks (manapi::task_types type, std::size_t sz);

        void release_tasks(manapi::task_types type, std::size_t sz) MANAPICORE_NOEXCEPT;

        bool try_task ();

        void set_notify () MANAPICORE_NOEXCEPT;

        void set_notify_cb (std::move_only_function<void()> ontask) MANAPICORE_NOEXCEPT;

        void stop () MANAPICORE_NOEXCEPT;

        void start ();

        void append_task (std::move_only_function<void()> &&cb);

        void append_task(const std::coroutine_handle<>& handle);

        void join () MANAPICORE_NOEXCEPT;
    private:
        std::unique_ptr<data_t> m_data;
    };
}
