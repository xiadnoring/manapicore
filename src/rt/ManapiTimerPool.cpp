#include <thread>
#include <limits>

#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/rt/ManapiEventStructures.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiEventLoop.hpp>
#include "../detail/ManapiUtils.hpp"
#include "../detail/ManapiEventStructuresInternal.hpp"
#include "../detail/ManapiAsyncInternal.hpp"

enum timerpool_flags {
    TIMERPOOL_FLAG_ACTIVE = 1,
    TIMERPOOL_FLAG_RUNNING = 2
};

namespace manapi {
    /* internal: was public sorted_storage typedefs */
    using timer_sorted_key = std::pair<std::chrono::steady_clock::time_point, std::shared_ptr<timer::timer_data_t>>;
    struct timer_sorted_compare_t {
        bool operator()(const timer_sorted_key &a, const timer_sorted_key &b) const MANAPICORE_NOEXCEPT;
    };
    using timer_sorted_storage = std::set<timer_sorted_key, timer_sorted_compare_t>;
}

struct manapi::timer_pool::data_t {
    timer_sorted_storage sorted_tasks;
    int flags;
    std::shared_ptr<ev::timer> timer;
    std::size_t importants;
};

bool manapi::timer_sorted_compare_t::operator()(const timer_sorted_key &a, const timer_sorted_key &b) const MANAPICORE_NOEXCEPT {
    return a.first < b.first;
}

static manapi::status_or<manapi::timer> timerpool__append(manapi::timer_pool *tpool, std::chrono::milliseconds duration, manapi::timer::async_cb_t async_task, manapi::timer::sync_cb_t task, bool interval, manapi::timer_types type) MANAPICORE_NOEXCEPT {
    try {
        manapi::timer timertask{};

        if (task) {
            auto res = manapi::timer::create(interval, type, (std::move(task)));
            if (!res)
                return std::move(res);
            timertask = res.unwrap();
        }

        if (async_task) {
            auto res = manapi::timer::create(interval, type, (std::move(async_task)));
            if (!res)
                return std::move(res);
            timertask = res.unwrap();
        }

        auto data = timertask.data();

        data->delay = duration;
        data->point = std::chrono::steady_clock::now() + data->delay;

        auto res = tpool->again_timer(std::move(data));
        if (!res)
            return res;

        return timertask;
    }
    catch (std::bad_alloc const &) {
        return manapi::status_resource_exhausted();
    }
    catch (std::exception const &e) {
        manapi_log_error(e.what());
    }
    return manapi::status_internal();
}

static int64_t timerpool_calculate_repeat(const std::shared_ptr<manapi::timer_pool::data_t> &data_) {
    if (data_->sorted_tasks.empty()) {
        return -1;
    }

    auto know = std::chrono::steady_clock::now();
    auto pnt = data_->sorted_tasks.begin()->first;

    if (pnt <= know) {
        return 0;
    }

    return static_cast<int64_t>((std::chrono::duration_cast<std::chrono::milliseconds>(pnt - know)).count());
}

static bool timerpool__reinit_timer(const std::shared_ptr<manapi::timer_pool::data_t> &data_) MANAPICORE_NOEXCEPT {
    if (data_->timer) {
        auto const delay = ::timerpool_calculate_repeat(data_);

        if (data_->timer->is_active()) {
            data_->timer->stop();
        }

        if (delay >= 0) {
            data_->timer->start(static_cast<uint64_t>(delay), 1);
        }
    }

    return true;
}

static void timerpool__stop(std::shared_ptr<manapi::timer_pool::data_t> data) MANAPICORE_NOEXCEPT {
    if (data->flags & TIMERPOOL_FLAG_ACTIVE) {
        data->flags ^= TIMERPOOL_FLAG_ACTIVE;
    }
    if (!data->importants) {
        if (data->timer) {
            ::uv_unref ((uv_handle_t *)data->timer.get());
            //::uv_print_all_handles(manapi::rt::current()->eventloop()->loop(), stdout);
            //int const res1 = ::uv_loop_alive(manapi::rt::current()->eventloop()->loop());
            //manapi_log_trace(manapi::debug::LOG_TRACE_LOW, "timer_pool:uv_loop_alive1 returned %d", res1);
            //assert(!data->timer->stop());
//            ::uv_unref((uv_handle_t *)data->timer.get());
            int const res = ::uv_loop_alive(manapi::rt::eventloop()->loop());
            //::uv_print_all_handles(manapi::rt::current()->eventloop()->loop(), stdout);
            //assert(!data->timer->start(0, 1));
//            ::uv_ref ((uv_handle_t *)data->timer.get());
            //manapi_log_trace(manapi::debug::LOG_TRACE_LOW, "timer_pool:uv_loop_alive returned %d", res);
            if (!res) {
                manapi::rt::eventloop()->stop_watcher(std::move(data->timer));
            }
        }
        else {
            manapi_log_trace(manapi::debug::LOG_TRACE_HARD, "timer_pool:data->timer is NULL");
        }
    }
    else {
        manapi_log_trace(manapi::debug::LOG_TRACE_HARD, "timer_pool:data->importants is %d", data->importants);
    }
}


static void timerpool__start(const std::shared_ptr<manapi::timer_pool::data_t> &data) MANAPICORE_NOEXCEPT {
    if (data->flags & TIMERPOOL_FLAG_RUNNING) {
        /* it is already running */
        return;
    }

    auto now = std::chrono::steady_clock::now();
    data->flags |= TIMERPOOL_FLAG_RUNNING;

    const bool active = data->flags & TIMERPOOL_FLAG_ACTIVE;

    while (!data->sorted_tasks.empty()) {
        auto sorted_task = data->sorted_tasks.begin();

        if (now < sorted_task->first) {
            break;
        }

        if (sorted_task->second->flags & manapi::TIMER_TASK_ACTIVE) {
            auto exdata = data->sorted_tasks.extract(sorted_task);
            auto &task = exdata.value().second;
            const bool important = task->flags & manapi::TIMER_TASK_IMPORTANT;

            task->flags ^= manapi::TIMER_TASK_ACTIVE;
            if (important) {
                if (!(task->flags & manapi::TIMER_TASK_IS_ASYNC)) {
                    data->importants--;
                }

                manapi::internal::timer__call(task);
            }
            else if (active || !(task->flags & manapi::TIMER_TASK_POOR)) {
                manapi::internal::timer__call(task);
            }
        }
    }

    if (!data->importants && !active) {
        ::timerpool__stop(data);
    }

    if (data->flags & TIMERPOOL_FLAG_RUNNING)
        data->flags ^= TIMERPOOL_FLAG_RUNNING;

    ::timerpool__reinit_timer(data);
}

static manapi::status timerpool__init_timer(const std::shared_ptr<manapi::timer_pool::data_t> &data) MANAPICORE_NOEXCEPT {
    try {
        if (manapi::runtime_exists()) {
            if (!!data->timer) {
                ::uv_ref ((uv_handle_t *)data->timer.get());
            } else {
                data->timer = manapi::rt::eventloop()->create_watcher_timer(
                        [data](const std::shared_ptr<manapi::ev::timer> &)
                                -> void {
                            ::timerpool__start(data);
                        }).unwrap();

                if (data->timer->start(0, 1)) {
                    data->timer = nullptr;
                    return manapi::status_unknown("timer::start");
                }
            }
        }
        return manapi::status_ok();
    }
    catch (std::exception const &e) {
        manapi_log_error(e.what());
        return manapi::status_unknown();
    }
}

static void timerpool__erase_task(const std::shared_ptr<manapi::timer_pool::data_t> &data, manapi::timer_sorted_storage::iterator sorted_task) MANAPICORE_NOEXCEPT {
    if (!data->sorted_tasks.empty()) {
        if (sorted_task->second->flags & manapi::TIMER_TASK_IMPORTANT) {
            data->importants--;
        }

        if (data->sorted_tasks.begin() == sorted_task) {
            sorted_task = data->sorted_tasks.erase(sorted_task);
            timerpool__reinit_timer(data);
        }
        else {
            sorted_task = data->sorted_tasks.erase(sorted_task);
        }


        if (!data->importants && !(data->flags & TIMERPOOL_FLAG_ACTIVE)) {
            //data_->events->stop_watcher(std::move(data_->timer));
            ::timerpool__stop(data);
        }
    }
}

manapi::timer_pool::timer_pool() = default;

manapi::status_or<std::shared_ptr<manapi::timer_pool>> manapi::timer_pool::create() MANAPICORE_NOEXCEPT {
    try {
        auto d = std::make_shared<timer_pool>();
        d->m_data = std::make_shared<data_t>(timer_sorted_storage(), 0, nullptr);
        return d;
    }
    catch (std::exception const &e) {
        manapi_log_error(e.what());
        return status_resource_exhausted();
    }
}

manapi::timer_pool::~timer_pool() {
    if (!this->m_data) {
        /* partially constructed (e.g. OOM in create()) — nothing to release */
        return;
    }
    if (!!this->m_data->timer) {
        manapi_log_warn("invalid operation: removing timer object");
        this->m_data->timer.reset();
    }
    this->stop();
}

manapi::timer_pool::timer_pool(timer_pool &&n) MANAPICORE_NOEXCEPT {
    this->m_data = std::move(n.m_data);
}

manapi::timer_pool & manapi::timer_pool::operator=(timer_pool &&n) MANAPICORE_NOEXCEPT {
    this->m_data = std::move(n.m_data);
    return *this;
}

manapi::timer_pool::timer_pool(const timer_pool &n) {
    this->m_data = n.m_data;
}

manapi::timer_pool & manapi::timer_pool::operator=(const timer_pool &n) {
    if (this != &n) {
        this->m_data = n.m_data;
    }
    return *this;
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_timer_sync(size_t ms, manapi::timer::sync_cb_t task) MANAPICORE_NOEXCEPT {
    return this->append_timer_sync(ms, TIMER_DEFAULT, std::move(task));
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_timer_sync(size_t ms, timer_types type, manapi::timer::sync_cb_t task) MANAPICORE_NOEXCEPT {
    return ::timerpool__append(this, std::chrono::milliseconds(ms), nullptr, std::move(task), false, type);
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_timer_async(size_t ms, manapi::timer::async_cb_t task) MANAPICORE_NOEXCEPT {
    return this->append_timer_async(ms, TIMER_DEFAULT, std::move(task));
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_timer_async(size_t ms, timer_types type, manapi::timer::async_cb_t task) MANAPICORE_NOEXCEPT {
    return ::timerpool__append(this, std::chrono::milliseconds(ms), std::move(task), nullptr, false, type);
}

void manapi::timer_pool::remove_timer(std::shared_ptr<timer::timer_data_t> data) MANAPICORE_NOEXCEPT {
    assert(data->flags & TIMER_TASK_ENABLED);
    data->flags ^= TIMER_TASK_ENABLED;
    auto const it = this->m_data->sorted_tasks.find(decltype(this->m_data->sorted_tasks)::key_type{data->point, std::move(data)});
    if (it != this->m_data->sorted_tasks.end()) {
        ::timerpool__erase_task(this->m_data, it);
    }
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_interval_async(size_t ms, manapi::timer::async_cb_t task) MANAPICORE_NOEXCEPT {
    return this->append_interval_async(ms, TIMER_DEFAULT, std::move(task));
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_interval_sync(size_t ms, manapi::timer::sync_cb_t task) MANAPICORE_NOEXCEPT {
    return this->append_interval_sync(ms, TIMER_DEFAULT, std::move(task));
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_interval_async(size_t ms, timer_types type, manapi::timer::async_cb_t task) MANAPICORE_NOEXCEPT {
    return ::timerpool__append(this, std::chrono::milliseconds(ms), std::move(task), nullptr, true, type);
}

manapi::status_or<manapi::timer> manapi::timer_pool::append_interval_sync(size_t ms, timer_types type, manapi::timer::sync_cb_t task) MANAPICORE_NOEXCEPT {
    return ::timerpool__append(this, std::chrono::milliseconds(ms), nullptr, std::move(task), true, type);
}

manapi::status manapi::internal::timer__update_interval_state(const std::shared_ptr<timer::timer_data_t> &data) MANAPICORE_NOEXCEPT {
    manapi::status st;
    try {
        auto &tp_data = manapi::rt::timer_pool()->data();

        if (data->flags & TIMER_TASK_IMPORTANT) {
            tp_data->importants++;
            ::timerpool__init_timer(tp_data).unwrap();
        }

        data->point = std::chrono::steady_clock::now() + data->delay;

        auto res = tp_data->sorted_tasks.insert({data->point, (data)});
        if (res.second) {
            data->flags |= TIMER_TASK_ACTIVE;

            if (tp_data->sorted_tasks.begin() == res.first) {
                ::timerpool__reinit_timer(tp_data);
            }

            return status_ok();
        }
        else {
            st = manapi::status_unknown("timer_pool:failed");
        }
    }
    catch (std::bad_alloc const &) {
        st = status_resource_exhausted();
    }
    catch (std::exception const &e) {
        st = manapi::status_unknown("timer_pool:failed");
        manapi_log_error(e.what());
    }

    if (data->flags & TIMER_TASK_IMPORTANT)
        manapi::internal::timer__unref_important ();

    return std::move(st);
}

void manapi::internal::timer__unref_important() MANAPICORE_NOEXCEPT {
    auto &tp_data = manapi::rt::timer_pool()->data();
    tp_data->importants--;

    if (!tp_data->importants && !(tp_data->flags & TIMERPOOL_FLAG_ACTIVE)) {
        ::timerpool__stop(tp_data);
    }
}

manapi::status manapi::timer_pool::again_timer(std::shared_ptr<manapi::timer::timer_data_t> data) MANAPICORE_NOEXCEPT {
    manapi::status st;

    try {
        auto const point = data->point;

        if (data->flags & TIMER_TASK_IMPORTANT) {
            this->m_data->importants++;
            ::timerpool__init_timer(this->m_data).unwrap();
        }

        auto const res = this->m_data->sorted_tasks.insert({point, (data)});

        if (res.second) {

            data->flags |= TIMER_TASK_ACTIVE;

            if (res.first == this->m_data->sorted_tasks.begin()) {
                ::timerpool__reinit_timer(this->m_data);
            }

            return status_ok();
        }
        else {
            st = status_unknown("timer_pool:failed");
        }
    }
    catch (std::bad_alloc const &) {
        st = status_resource_exhausted();
    }
    catch (std::exception const &e) {
        manapi_log_error(e.what());
        st = manapi::status_unknown("timer_pool:failed");
    }

    if (data->flags & TIMER_TASK_IMPORTANT)
        manapi::internal::timer__unref_important ();

    return std::move(st);
}

manapi::ev::status manapi::timer_pool::start() MANAPICORE_NOEXCEPT {
    if ((this->m_data->flags & TIMERPOOL_FLAG_ACTIVE)) {
        return manapi::status_ok();
    }

    try {
        auto result = ::timerpool__init_timer(this->m_data);
        if (!result) {
            return result;
        }

        ::timerpool__reinit_timer(this->m_data);

        this->m_data->flags |= TIMERPOOL_FLAG_ACTIVE;

        return manapi::status_ok();
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

void manapi::timer_pool::stop () MANAPICORE_NOEXCEPT {
    if (this->m_data)
        return ::timerpool__stop(this->m_data);
}

void manapi::timer_pool::run_once() MANAPICORE_NOEXCEPT {
    if (this->m_data)
        ::timerpool__start(this->m_data);
}

void manapi::timer_pool::clear() MANAPICORE_NOEXCEPT {
    if (!this->m_data)
        return;
    if (!(this->m_data->flags & TIMERPOOL_FLAG_ACTIVE)) {
        for (auto &p : this->m_data->sorted_tasks) {
            assert (p.second->flags & TIMER_TASK_ENABLED);
            p.second->flags ^= TIMER_TASK_ENABLED;
        }

        this->m_data->sorted_tasks.clear();
        this->m_data->importants = 0;

        if (!!this->m_data->timer)
            ::uv_unref ((uv_handle_t *)this->m_data->timer.get());

        ::timerpool__reinit_timer(this->m_data);
    }
}

const std::shared_ptr<manapi::timer_pool::data_t> & manapi::timer_pool::data() {
    return this->m_data;
}
