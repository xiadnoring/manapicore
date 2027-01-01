#pragma once

#include <memory>

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/mem/ManapiAllocator.hpp>
#include <manapicore/rt/ManapiStopToken.hpp>

namespace manapi {
    class logger;

    class runtime;

    class loop_thread;
}

namespace manapi::rt {
    /* provides an async runtime */
    typedef std::shared_ptr<runtime> shared_runtime;
    /* provides a task pool */
    typedef std::shared_ptr<manapi::event_task_pool> shared_event_task_pool;
    /* provides a task pool */
    typedef std::shared_ptr<manapi::worker_pool> shared_worker_pool;
    /* provides a logger */
    typedef std::shared_ptr<logger> shared_logger;
    /* provides a runtime by thread */
    typedef std::shared_ptr<loop_thread> shared_loop_thread;
    /* default after work callback */
    typedef std::move_only_function<void(std::exception_ptr err)> run_cb;
    /* after work callback with params */
    template<typename T>
    using run_cb_with_value = std::move_only_function<void(std::exception_ptr err, T *value)>;

    /**
     * Run an async task
     * @tparam T the type of the returned value
     * @param task the task
     * @param onfinish the after work callback with the result
     */
    template<typename T = void>
    requires(std::is_same_v<T, void>)
    void run(manapi::future<T> &&task, run_cb &&onfinish);

    /**
     * Run an async task
     *
     * @tparam T the type of the returned value
     * @param executor the task
     * @param onfinish the after work callback with the result
     */
    template<typename T = void>
    requires(std::is_same_v<T, void>)
    void run (auto && executor, run_cb&& onfinish );

    /**
     * Run an async task
     *
     * @tparam T the type of the returned value
     * @param task the task
     * @param onfinish the after work callback with the result
     */
    template<typename T>
    requires(!std::is_same_v<T, void>)
    void run(manapi::future<T> &&task, run_cb_with_value<T> &&onfinish);

    /**
     * Run an async task
     *
     * @tparam T the type of the returned value
     * @param executor the task
     * @param onfinish the after work callback with the result
     */
    template<typename T>
    requires(!std::is_same_v<T, void>)
    void run (auto && executor, run_cb_with_value<T> &&onfinish);

    /**
     * Run an async task
     * @tparam T the type of the returned value
     * @param task the task
     */
    template<typename T>
    void run(manapi::future<T> &&task);

    /**
     * Run an async task
     *
     * @param executor the task
     */
    void run (auto && executor);
}

namespace manapi {
#if defined (__unix__) || defined(__APPLE__)
    struct sigset_t : public ::sigset_t {};
#else
#   define MANAPICORE_SIGSET_NWORDS (1024 / (8 * sizeof (unsigned long int)))
    struct sigset_t {
        unsigned long int payload[MANAPICORE_SIGSET_NWORDS];
    };
#   undef MANAPICORE_SIGSET_NWORDS
#endif
    class allocator;

    class event_loop;

    class timer_pool;

    class worker_pool;

    class event_task_pool;
}

namespace manapi::rt {
    /* provides a timer pool */
    typedef std::shared_ptr<manapi::timer_pool> shared_timer_pool;
    /* provides a timer pool */
    typedef std::shared_ptr<manapi::worker_pool> shared_worker_pool;
    /* provides an event loop */
    typedef std::shared_ptr<manapi::event_loop> shared_event_loop;
    /* provides an event loop */
    typedef std::shared_ptr<manapi::allocator> shared_allocator;
}

#if defined (__unix__) || defined(__APPLE__)
#   include <pthread.h>
#endif

namespace manapi {
    /**
     * provides a runtime
     */
    class loop_thread {
    public:
        /**
         * initialize the runtime
         * @param eventloop the event loop
         * @param taskpool the task pool
         * @param timer_pool the timer pool
         * @param logger the logger
         */
        loop_thread (rt::shared_event_loop eventloop, rt::shared_worker_pool taskpool, rt::shared_timer_pool timer_pool, rt::shared_logger logger);

        /**
         * set as the default runtime in the thread
         * @param thr the runtime
         */
        static void current (std::shared_ptr<loop_thread> thr) MANAPICORE_NOEXCEPT;

        /**
         * deconstructor
         */
        virtual ~loop_thread();

        /**
         * get the event loop
         * @return the event loop
         */
        MANAPICORE_NODISCARD const rt::shared_event_loop& eventloop() MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD const rt::shared_worker_pool &worker_pool();

        /**
         * get the timer pool
         * @return the timer pool
         */
        MANAPICORE_NODISCARD const rt::shared_timer_pool &timer_pool() MANAPICORE_NOEXCEPT;

        /**
         * get the event task pool
         * @return the event task pool
         */
        MANAPICORE_NODISCARD const rt::shared_event_task_pool &task_pool () MANAPICORE_NOEXCEPT;

        /**
         * get the logger
         * @return the logger
         */
        MANAPICORE_NODISCARD const rt::shared_logger &logger() MANAPICORE_NOEXCEPT;

        /**
         * get the memory fabric
         * @return the memory fabric
         */
        MANAPICORE_NODISCARD const rt::shared_allocator &allocator () MANAPICORE_NOEXCEPT;

        /**
         * start working synchronously
         */
        virtual manapi::ev::status start ();

        /**
         * stop working
         * @return
         */
        virtual void send_stop ( manapi::stop_token token ) MANAPICORE_NOEXCEPT;

        manapi::future<> stop ();
    protected:
        int m_flags;

        rt::shared_event_loop m_eventloop;

        rt::shared_timer_pool m_timer_pool;

        rt::shared_worker_pool m_taskpool;

        rt::shared_logger m_logger;

        rt::shared_allocator m_allocator;
    };

    typedef std::shared_ptr<loop_thread> shared_loop_thread;

    class runtime : public loop_thread, public std::enable_shared_from_this<runtime> {
        /**
         * initialize the runtime
         * @param eventloop the event loop
         * @param taskpool the task pool
         * @param timer_pool the timer pool
         * @param logger the logger
         */
        runtime (rt::shared_event_loop eventloop, rt::shared_worker_pool taskpool, rt::shared_timer_pool timer_pool, rt::shared_logger logger);
    public:

        /**
         * deconstructor
         */
        ~runtime() override;

        /**
         * create a runtime and return it
         * @return
         */
        static manapi::status_or<std::shared_ptr<runtime>> create () MANAPICORE_NOEXCEPT;

        /**
         * create a runtime and return it
         * @param threadnum the additional threads
         * @return
         */
        static manapi::status_or<std::shared_ptr<runtime>> create (std::size_t threadnum) MANAPICORE_NOEXCEPT;

        /**
         * run flags for runtime::run
         */
        enum run_flags {
            RUN_FLAG_DEFAULT = 0,                  /* setup signal interrupt handlers */
            RUN_FLAG_NO_INTERRUPT_HANDLER = 1<<0   /* don't install the interrupt handlers */
        };

        /**
         * run the callback in all contexts
         * @param loops the count of copies of the runtime
         * @param pflags the run flags
         * @param callback the callback
         */
        manapi::status run (std::size_t loops, run_flags pflags, std::function<void(std::function<void()> bind)> callback) MANAPICORE_NOEXCEPT;

        /**
         * run the callback in the runtime (RUN_FLAG_DEFAULT)
         * @param loops the count of copies of the runtime
         * @param callback the callback
         */
        manapi::status run (std::size_t loops, std::function<void(std::function<void()> bind)> callback) MANAPICORE_NOEXCEPT;

        /**
         * run the callback in the runtime
         * @param callback the callback
         */
        void run (std::function<void(std::function<void()> bind)> callback);

        /**
         * set the thread pool size for filesystem operations
         * @param cnt
         */
        static void set_fs_threadpool_size (std::size_t cnt = 4) MANAPICORE_NOEXCEPT;

        /**
         * create a blocked signals runtime
         * @return the blocked signals runtime
         */
        static std::unique_ptr<manapi::sigset_t> blocked_signals () MANAPICORE_NOEXCEPT;

        static manapi::sigset_t *block_signals () MANAPICORE_NOEXCEPT;

        static void block_signals (std::unique_ptr<manapi::sigset_t> n) MANAPICORE_NOEXCEPT;
    private:
        /**
         * global blocked signals storage
         */
        static std::unique_ptr<manapi::sigset_t> m_gbs;
        /* copies */
        std::vector<rt::shared_loop_thread> m_loops;
    };

    template<typename T = void>
    struct async_task_t {
        manapi::future<T> task;
        char flags;
    };

    template<typename T>
    requires(!std::is_same_v<T, void>)
    manapi::future<T> blank_future(T &&n) { co_return std::forward<decltype(n)>(n); }

    template<typename T>
    requires(!std::is_same_v<T, void>)
    manapi::future<T> blank_future(const T &n) { co_return std::forward<decltype(n)>(n); }

    template<typename T>
    requires(std::is_same_v<T, void>)
    manapi::future<T> blank_future () { co_return; }
}


namespace manapi::rt::internal {
    enum async_task_flags {
        ASYNC_TASK_FLAG_EXECUTED = 1
    };

    void run_prepare_error_ (std::exception_ptr err) MANAPICORE_NOEXCEPT;

    void run_prepare_std_exception_ (std::exception const &e) MANAPICORE_NOEXCEPT;

    void run_prepare_manapi_exception_ (manapi::exception &e) MANAPICORE_NOEXCEPT;

    /**
     * FOR INTERNAL USE ONLY
     * @param task_data the task data
     * @param onfinish the callback
     */
    inline void run_prepare_(std::unique_ptr<manapi::async_task_t<void>> &&task_data, run_cb &&onfinish) {

        task_data->task.onfinish([task = task_data.get(), onfinish = std::forward<decltype(onfinish)>(onfinish)] (std::exception_ptr err) mutable -> void {
            try { onfinish(std::move(err)); }
            catch (manapi::exception &e) { run_prepare_manapi_exception_(e); }
            catch (std::exception const &e) { run_prepare_std_exception_(e); }

            if (task->flags & ASYNC_TASK_FLAG_EXECUTED) { rt::coro_finish(task->task.release()); delete task; }
            else { task->flags |= ASYNC_TASK_FLAG_EXECUTED; }
        });

        task_data->task();
        auto const rhs = task_data->flags & ASYNC_TASK_FLAG_EXECUTED;
        task_data->flags |= ASYNC_TASK_FLAG_EXECUTED;
        if (!rhs) task_data.release();
    }

    /**
     * FOR INTERNAL USE ONLY
     * @tparam T the type of the returned value
     * @param task_data the task data
     * @param onfinish the callback
     */
    template<typename T>
    void run_prepare_(std::unique_ptr<manapi::async_task_t<T>> &&task_data, run_cb_with_value<T> &&onfinish) {

        task_data->task.onfinish([task = task_data.get(), onfinish = std::forward<decltype(onfinish)>(onfinish)] (std::exception_ptr err, T *value) mutable -> void {
            try { onfinish(std::move(err), value); }
            catch (manapi::exception &e) { internal::run_prepare_manapi_exception_(e); }
            catch (std::exception const &e) { internal::run_prepare_std_exception_(e); }
            if (task->flags & ASYNC_TASK_FLAG_EXECUTED) { rt::coro_finish(task->task.release()); delete task; }
            else { task->flags |= ASYNC_TASK_FLAG_EXECUTED; }
        });


        task_data->task();
        auto const rhs = task_data->flags & ASYNC_TASK_FLAG_EXECUTED;
        task_data->flags |= ASYNC_TASK_FLAG_EXECUTED;
        if (!rhs) task_data.release();
    }

    /**
     * FOR INTERNAL USE ONLY
     * @param task_data the task data
     */
    inline void run_prepare_(std::unique_ptr<manapi::async_task_t<void>> &&task_data) {

        task_data->task.onfinish([task = task_data.get()] (std::exception_ptr err) mutable -> void {
            if (err)
                run_prepare_error_(std::move(err));

            if (task->flags & ASYNC_TASK_FLAG_EXECUTED) { rt::coro_finish(task->task.release()); delete task; }
            else { task->flags |= ASYNC_TASK_FLAG_EXECUTED; }
        });

        task_data->task();
        auto const rhs = task_data->flags & ASYNC_TASK_FLAG_EXECUTED;
        task_data->flags |= ASYNC_TASK_FLAG_EXECUTED;
        if (!rhs) task_data.release();
    }

    /**
     * FOR INTERNAL USE ONLY
     * @tparam T the type of the returned value
     * @param task_data the task data
     */
    template<typename T>
    void run_prepare_(std::unique_ptr<manapi::async_task_t<T>> &&task_data) {

        task_data->task.onfinish([task = task_data.get()] (std::exception_ptr err, T *) mutable -> void {
            if (err) internal::run_prepare_error_(std::move(err));
            if (task->flags & ASYNC_TASK_FLAG_EXECUTED) { rt::coro_finish(task->task.release()); delete task; }
            else { task->flags |= ASYNC_TASK_FLAG_EXECUTED; }
        });


        task_data->task();
        auto const rhs = task_data->flags & ASYNC_TASK_FLAG_EXECUTED;
        task_data->flags |= ASYNC_TASK_FLAG_EXECUTED;
        if (!rhs) task_data.release();
    }
}

namespace manapi::rt {
    /**
     * Safe lambda call
     * @tparam T the type of the returned value
     * @param executer the callback
     * @return the result
     */
    template<typename T>
    std::invoke_result_t <T> invoke (T executer) {
        co_return co_await executer();
    }

    /**
     * Safe lambda call
     * in the asynchronously runtime without memory leak
     * @tparam T the type of the returned value
     * @tparam Args types of args
     * @param executer the callback
     * @param args callback args
     * @return the result
     */
    template<typename T, typename ...Args>
    std::invoke_result_t <T, Args...> invoke (T executer, Args... args) {
        co_return co_await executer(std::move(args)...);
    }

    template<typename T>
    requires(std::is_same_v<T, void>)
    void run (auto && executor,  run_cb &&onfinish ) {
        rt::run<T> (manapi::rt::invoke(std::forward<decltype(executor)>(executor)), std::forward<decltype(onfinish)>(onfinish));
    }

    template<typename T>
    requires(!std::is_same_v<T, void>)
    void run (auto &&executor, run_cb_with_value<T> &&onfinish) {
        rt::run<T> (manapi::rt::invoke(std::forward<decltype(executor)>(executor)), std::forward<decltype(onfinish)>(onfinish));
    }

    template<typename T>
    requires(!std::is_same_v<T, void>)
    void run(manapi::future<T> &&task, run_cb_with_value<T> &&onfinish) {
        async_task_t<T>*  ptr = new async_task_t<T>(future<T>{nullptr});
        std::unique_ptr<async_task_t<T>> task_data(ptr);
        task_data->task = manapi::future<T>{task.release()};
        internal::run_prepare_<T>(std::move(task_data), std::forward<decltype(onfinish)>(onfinish));
    }

    template<typename T>
    requires(std::is_same_v<T, void>)
    void run(manapi::future<T> &&task, run_cb &&onfinish) {
        async_task_t<T>* ptr = new async_task_t<T>(future<T>{nullptr});
        std::unique_ptr<async_task_t<T>> task_data(ptr);
        task_data->task = manapi::future<T>{task.release()};
        internal::run_prepare_ (std::move(task_data), std::forward<decltype(onfinish)>(onfinish));
    }

    void run (auto && executor ) {
        rt::run (manapi::rt::invoke(std::forward<decltype(executor)>(executor)));
    }

    template<typename T>
    void run(manapi::future<T> &&task) {
        async_task_t<T>* ptr = new async_task_t<T>(future<T>{nullptr});
        std::unique_ptr<async_task_t<T>> task_data(ptr);
        task_data->task = manapi::future<T>{task.release()};
        internal::run_prepare_ (std::move(task_data));
    }
}
