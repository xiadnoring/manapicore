#include <csignal>
#include <cassert>
#include <future>

#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/log/ManapiDebug.hpp>
#include "../detail/ManapiUtils.hpp"

#define THREADPOOL__PREALLOC_ALIGN ((std::size_t)512)

enum threadpool__flags {
    THREADPOOL__FLAG_ACTIVE = 1<<0,
    THREADPOOL__FLAG_NOTIFY = 1<<1
};

typedef std::vector<manapi::chain<std::move_only_function<void()>>> manapi__tasks_by_thread_t;

struct manapi::worker_pool::data_t {
    std::size_t m_threadnum;

    std::vector <std::thread> m_threads;

    std::mutex m_m;

    std::condition_variable m_cv;

    manapi__tasks_by_thread_t m_tasks_by_thread;

    std::vector <std::move_only_function<void()>> m_tasks;

    int m_flags;

    std::size_t m_reserved_tasks;

    std::size_t m_reserved_handlers;
};

struct manapi::event_task_pool::data_t {
    int m_flags;

    std::vector <std::move_only_function<void()>> m_tasks;

    std::vector <std::coroutine_handle<>> m_handlers;

    std::move_only_function<void()> m_ontask;

    std::size_t m_reserved_tasks;

    std::size_t m_reserved_handlers;
};

union threadpool__source {
    ~threadpool__source() {}

    std::move_only_function<void()> cb{};
    std::coroutine_handle<> handle;
};

static void task_doit(std::move_only_function<void()>&task) MANAPICORE_NOEXCEPT {
    assert((task));
    try {
        task();
    }
    catch (const manapi::exception &e) {
        manapi_log_warn("unexpected exception in the task with error code %d: %s", static_cast<int>(e.errc()), e.what());
    }
    catch (const std::exception &e) {
        manapi_log_warn( "unexpected exception in the task: %s", e.what());
    }
}

static void task_doit(std::coroutine_handle<> &task) MANAPICORE_NOEXCEPT {
    assert((task));

    try {
        manapi::rt::coro_resume(task);
    }
    catch (const manapi::exception &e) {
        manapi_log_warn("unexpected exception in the task with error code %d: %s", static_cast<int>(e.errc()), e.what());
    }
    catch (const std::exception &e) {
        manapi_log_warn( "unexpected exception in the task: %s", e.what());
    }
}

static int mthreadpool_publ_get_task(manapi::worker_pool::data_t *data, threadpool__source *source) MANAPICORE_NOEXCEPT {
    // data->m_m must be acquired

    // std::lock_guard<std::mutex> lk (data->m_m);

    if (!data->m_tasks.empty()) {
        new (&source->cb) decltype(source->cb) (std::move(data->m_tasks.back()));
        data->m_tasks.pop_back ();
        return 1;
    }

    return 0;
}

static int mthreadpool_get_task(manapi::worker_pool::data_t *data, std::size_t index, threadpool__source *source) MANAPICORE_NOEXCEPT {
    // data->m_m must be acquired

    // std::lock_guard<std::mutex> lk (data->m_m);

    if ( index < data->m_tasks_by_thread.size() && !data->m_tasks_by_thread[index].empty()) {
        new (&source->cb) decltype(source->cb) (std::move(data->m_tasks_by_thread[index].back()));
        data->m_tasks_by_thread[index].pop_back();
        return 1;
    }

    if (!data->m_tasks.empty()) {
        new (&source->cb) decltype(source->cb) (std::move(data->m_tasks.back()));
        data->m_tasks.pop_back ();
        return 1;
    }

    return 0;
}

static void mthreadpool_run(manapi::worker_pool::data_t *data, std::size_t index) {
    threadpool__source source;


    while (true) {
        std::unique_lock<std::mutex> lk (data->m_m);

        if (!(data->m_flags & THREADPOOL__FLAG_ACTIVE)) break;

        switch (mthreadpool_get_task(data, index, &source)) {
            case 0: {
                /* predicate wait: a notify sent before we started waiting
                 * must not be lost (stop() or a task appended in between) */
                data->m_cv.wait(lk, [data, index] -> bool {
                    return !(data->m_flags & THREADPOOL__FLAG_ACTIVE)
                        || (index < data->m_tasks_by_thread.size() && !data->m_tasks_by_thread[index].empty())
                        || !data->m_tasks.empty();
                });

                break;
            }
            case 1:
                lk.unlock();

                task_doit(source.cb);
                source.cb.~move_only_function();

            break;
        }
    }
}



static void *mthreadpool_worker(void *arg, std::size_t index) {
    auto *pool = static_cast<manapi::worker_pool::data_t *> (arg);
    mthreadpool_run(pool, index);
    return pool;
}


namespace manapi {
    worker_pool::worker_pool(std::size_t thread_num) {
        this->m_data = std::make_unique<data_t>();
        this->m_data->m_flags = 0;
        this->m_data->m_threadnum = thread_num;
        this->m_data->m_threadnum = thread_num;
        this->m_data->m_tasks_by_thread.resize(this->m_data->m_threadnum);
        this->m_data->m_tasks.reserve(512);
    }

    
    worker_pool::~worker_pool() = default;

//
//    void worker_pool::resize(std::size_t thread_num) {
//        std::unique_lock<std::mutex> lk (this->m_data->m_m);
//
//        if (!(this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE)) {
//            this->m_data->m_threadnum = thread_num;
//            this->m_data->m_tasks_by_thread.resize(thread_num);
//            return;
//        }
//
//        /* stop()/join()/start() take m_m themselves: calling them while
//         * holding m_m would deadlock (stop re-locks it, and the workers
//         * can not take m_m to notice the stop while we hold it) */
//        lk.unlock();
//
//        this->stop();
//        this->join();
//        this->start();
//    }

    
    void worker_pool::stop() MANAPICORE_NOEXCEPT {
        std::lock_guard<std::mutex> lk (this->m_data->m_m);

        if (!(this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE)) {
            return;
        }

        this->m_data->m_flags ^= (THREADPOOL__FLAG_ACTIVE);

        /* notify under m_m: the workers check the predicate under m_m,
         * a notify sent outside it can slip between the check and the
         * sleep (lost wakeup -> join() hangs forever) */
        this->m_data->m_cv.notify_all();

        /* drop the queued tasks: after stop() they will never run, and a task
         * holding a loop_thread (which holds this pool) would otherwise keep
         * the whole pool alive forever (shared_ptr cycle) */
        try {
            this->m_data->m_tasks.clear();
            for (auto &q : this->m_data->m_tasks_by_thread) {
                q.clear();
            }
        }
        catch (...) {}
    }

    
    std::size_t worker_pool::size() const MANAPICORE_NOEXCEPT {
        return this->m_data->m_threadnum;
    }

    std::size_t worker_pool::tasks_size() const MANAPICORE_NOEXCEPT {
        std::lock_guard<std::mutex> lk (this->m_data->m_m);
        return this->m_data->m_tasks.size();
    }

    void worker_pool::clear() {
        std::lock_guard<std::mutex> lk (this->m_data->m_m);

        if (!(this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE)) {
            this->m_data->m_tasks.clear();
        }
    }

    
    void worker_pool::join() MANAPICORE_NOEXCEPT {
        for (auto &thread: this->m_data->m_threads) {
            thread.join();
        }

        this->m_data->m_threads.clear();
    }

    
    void worker_pool::for_all_threads(std::move_only_function<void(worker_thread *)> &&cb) {
        for (std::size_t i = 0; i < this->m_data->m_tasks_by_thread.size(); ++i) {
            worker_thread w (this->m_data.get(), i);

            cb(&w);
        }

        this->m_data->m_cv.notify_all();
    }


    worker_pool::worker_thread::worker_thread() : m_p(nullptr), m_indx(0) {}

    worker_pool::worker_thread::worker_thread(worker_pool::data_t *p, std::size_t indx) : m_p(p), m_indx(indx) {}

    std::size_t worker_pool::worker_thread::tasks_size() const MANAPICORE_NOEXCEPT {
        /* the null check must precede the lock: m_p->m_m dereferences m_p */
        if (!this->m_p) {
            return 0;
        }

        std::lock_guard<std::mutex> lk (this->m_p->m_m);

        if (this->m_indx >= this->m_p->m_tasks_by_thread.size()) {
            return 0;
        }

        return this->m_p->m_tasks_by_thread[this->m_indx].size();
    }

    void worker_pool::worker_thread::append_task(std::move_only_function<void()> &&cb) {
        {
            std::lock_guard<std::mutex> lk (this->m_p->m_m);
            this->m_p->m_tasks_by_thread[this->m_indx].push_back(std::move(cb));

            /* notify under m_m: without it a standalone append_task (outside
             * for_all_threads) would leave the worker sleeping forever */
            this->m_p->m_cv.notify_one();
        }
    }

    void worker_pool::worker_thread::release_task(std::move_only_function<void()> &&cb) MANAPICORE_NOEXCEPT {
        {
            std::lock_guard<std::mutex> lk (this->m_p->m_m);
            this->m_p->m_tasks_by_thread[this->m_indx].push_back(std::move(cb));
            this->m_p->m_cv.notify_one();
        }
    }

    
    void worker_pool::start() {
        std::lock_guard<std::mutex> lk (this->m_data->m_m);

        if (this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE) {
            return;
        }

        this->m_data->m_flags |= THREADPOOL__FLAG_ACTIVE;

        for (std::size_t i = 0; i < this->m_data->m_threadnum; ++i) {
            this->m_data->m_threads.emplace_back(mthreadpool_worker, this->m_data.get(), i);
        }
    }

    
    void worker_pool::append_task(std::move_only_function<void()> &&cb) {

        // obtain a mutex
        std::lock_guard<std::mutex> lk (this->m_data->m_m);

        {

            assert(!!cb);
            assert(this->m_data->m_tasks.capacity() >= this->m_data->m_reserved_tasks);
            if (this->m_data->m_tasks.capacity() - this->m_data->m_reserved_tasks == 0) {
                this->m_data->m_tasks.resize(this->m_data->m_tasks.size() + THREADPOOL__PREALLOC_ALIGN);
            }

            this->m_data->m_tasks.push_back(std::forward<decltype(cb)>(cb));
        }

        {
            /* notify under m_m — see stop(): prevents lost wakeups */
            this->m_data->m_cv.notify_one();
        }
    }

    void worker_pool::reserve_tasks(manapi::task_types type, std::size_t sz) {
        std::lock_guard<std::mutex> lk (this->m_data->m_m);
        std::size_t rez;
        switch (type) {
            case TASK_TYPE_FUNC:
                rez = this->m_data->m_tasks.size() + sz;
                this->m_data->m_tasks.reserve((rez + (THREADPOOL__PREALLOC_ALIGN - 1)) & ~(THREADPOOL__PREALLOC_ALIGN - 1));
                this->m_data->m_reserved_tasks += sz;
                break;
            case TASK_TYPE_HANDLE:
                break;
        }
    }

    void worker_pool::release_task(std::move_only_function<void()> &&cb) MANAPICORE_NOEXCEPT {
        std::lock_guard<std::mutex> lk(this->m_data->m_m);

        {
            assert(this->m_data->m_reserved_tasks >= 1);
            this->m_data->m_reserved_tasks -= 1;

            this->m_data->m_tasks.push_back(std::forward<decltype(cb)>(cb));
        }

        {
            /* notify under m_m — see stop(): prevents lost wakeups */
            this->m_data->m_cv.notify_one();
        }
    }

    void worker_pool::task() {
        threadpool__source source;

        std::unique_lock<std::mutex> lk (this->m_data->m_m);

        if ((this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE)) {
            switch (mthreadpool_publ_get_task(this->m_data.get(), &source)) {
                case 0: {
                    /* predicate wait: a notify sent before we started waiting
                     * must not be lost (stop() or a task appended in between) */
                    this->m_data->m_cv.wait(lk, [data = this->m_data.get()]
                        -> bool { return !(data->m_flags & THREADPOOL__FLAG_ACTIVE) || !data->m_tasks.empty(); });

                    break;
                }
                case 1:
                    lk.unlock();

                    task_doit(source.cb);
                    source.cb.~move_only_function();
                    break;
            }
        }
    }

    void worker_pool::notify_all() MANAPICORE_NOEXCEPT {
        this->m_data->m_cv.notify_all ();
    }

    event_task_pool::event_task_pool() {
        this->m_data = std::make_unique<data_t>();
        this->m_data->m_flags = 0;
        this->m_data->m_handlers.reserve(4096);
        this->m_data->m_tasks.reserve(1024);
    }

    
    event_task_pool::~event_task_pool() = default;

    std::size_t event_task_pool::tasks_size() const MANAPICORE_NOEXCEPT {
        return this->m_data->m_tasks.size() + this->m_data->m_handlers.size();
    }


    bool event_task_pool::try_task() {
        if (!this->m_data->m_tasks.empty()) {
            auto task = std::move(this->m_data->m_tasks.back());
            this->m_data->m_tasks.pop_back();

            manapi::rt::internal::current_stack_cnt_set(0);
            task_doit(task);

            return true;
        }

        if(!this->m_data->m_handlers.empty()) {
            auto task = this->m_data->m_handlers.back();
            this->m_data->m_handlers.pop_back();

            manapi::rt::internal::current_stack_cnt_set(0);
            task_doit(task);

            return true;
        }

        return false;
    }

    
    void event_task_pool::set_notify() MANAPICORE_NOEXCEPT {
        this->m_data->m_flags |= THREADPOOL__FLAG_NOTIFY;
    }

    
    void event_task_pool::set_notify_cb(std::move_only_function<void()> ontask) MANAPICORE_NOEXCEPT {
        this->m_data->m_ontask = std::move(ontask);
    }

    
    void event_task_pool::stop() MANAPICORE_NOEXCEPT {
        if (!(this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE)) {
            return;
        }

        this->m_data->m_flags ^= THREADPOOL__FLAG_ACTIVE;
    }

    
    void event_task_pool::start() {
        if (this->m_data->m_flags & THREADPOOL__FLAG_ACTIVE) {
            return;
        }

        this->m_data->m_flags |= THREADPOOL__FLAG_ACTIVE;
    }


    void event_task_pool::append_task(std::move_only_function<void()> &&cb) {

        assert(!!cb);
        assert(this->m_data->m_tasks.capacity() >= this->m_data->m_reserved_tasks);
        if (this->m_data->m_tasks.capacity() - this->m_data->m_reserved_tasks == 0) {
            this->m_data->m_tasks.resize(this->m_data->m_tasks.size() + (THREADPOOL__PREALLOC_ALIGN - 1));
        }
        
        this->m_data->m_tasks.push_back(std::forward<decltype(cb)>(cb));

        if ((this->m_data->m_flags & THREADPOOL__FLAG_NOTIFY) && this->m_data->m_ontask) {
            try {
                this->m_data->m_flags ^= THREADPOOL__FLAG_NOTIFY;
                this->m_data->m_ontask();
            }
            catch (std::exception const &e) {
                manapi_log_error("%s failed due to %s", "event thread pool: ontask()", e.what());
            }
        }
    }

    void event_task_pool::append_task(const std::coroutine_handle<> &handle) {

        assert(this->m_data->m_handlers.capacity() >= this->m_data->m_reserved_handlers);
        if (this->m_data->m_handlers.capacity() - this->m_data->m_reserved_handlers == 0) {
            this->m_data->m_handlers.resize(this->m_data->m_handlers.size() + THREADPOOL__PREALLOC_ALIGN);
        }

        this->m_data->m_handlers.push_back(handle);

        if ((this->m_data->m_flags & THREADPOOL__FLAG_NOTIFY) && this->m_data->m_ontask) {
            try {
                this->m_data->m_flags ^= THREADPOOL__FLAG_NOTIFY;
                this->m_data->m_ontask();
            }
            catch (std::exception const &e) {
                manapi_log_error("%s failed due to %s", "event thread pool: ontask()", e.what());
            }
        }
    }


    void event_task_pool::join() MANAPICORE_NOEXCEPT {

    }

    void event_task_pool::reserve_tasks(manapi::task_types type, std::size_t sz) {
        std::size_t rez;
        switch (type) {
            case TASK_TYPE_FUNC:
                rez = this->m_data->m_tasks.size() + sz;
                this->m_data->m_tasks.reserve((rez + (THREADPOOL__PREALLOC_ALIGN - 1)) & ~(THREADPOOL__PREALLOC_ALIGN - 1));
                this->m_data->m_reserved_tasks += sz;
                break;
            case TASK_TYPE_HANDLE:
                rez = this->m_data->m_handlers.size() + sz;
                this->m_data->m_handlers.reserve((rez + (THREADPOOL__PREALLOC_ALIGN - 1)) & ~(THREADPOOL__PREALLOC_ALIGN - 1));
                this->m_data->m_reserved_handlers += sz;
                break;
        }
    }

    void event_task_pool::release_tasks(manapi::task_types type, std::size_t sz) MANAPICORE_NOEXCEPT {
        switch (type) {
            case TASK_TYPE_FUNC:
                assert(this->m_data->m_reserved_tasks >= sz);
                this->m_data->m_reserved_tasks -= sz;
                break;
            case TASK_TYPE_HANDLE:
                assert(this->m_data->m_reserved_handlers >= sz);
                this->m_data->m_reserved_handlers -= sz;
                break;
        }
    }
}
