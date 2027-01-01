#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/log/ManapiLogger.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include "../detail/ManapiEventLoopInternal.hpp"

#include <thread>

#include "../detail/ManapiUtils.hpp"
#include "../detail/ManapiDefaultErrors.hpp"

std::unique_ptr<manapi::sigset_t> manapi::runtime::m_gbs = nullptr;

manapi::loop_thread::loop_thread(rt::shared_event_loop eventloop, rt::shared_worker_pool taskpool, rt::shared_timer_pool timer_pool, rt::shared_logger logger) {
    this->m_eventloop = std::move(eventloop);
    this->m_taskpool = std::move(taskpool);
    this->m_timer_pool = std::move(timer_pool);
    this->m_logger = std::move(logger);
    this->m_allocator = std::make_shared<manapi::allocator>();
    this->m_flags = 0;
}

manapi::loop_thread::~loop_thread() = default;

manapi::ev::status manapi::loop_thread::start() {
    manapi::ev::status st;
    this->m_eventloop->task_pool()->start();
    if (!(st = this->m_timer_pool->start())) return std::move(st);
    if (!(st = this->m_eventloop->run()) && st.code() != ERR_ABORTED) return std::move(st);
    return ev::status_ok();
}

void manapi::loop_thread::send_stop(manapi::stop_token token) MANAPICORE_NOEXCEPT {
    this->m_eventloop->send_stop(std::move(token));
}

const std::shared_ptr<manapi::event_loop> & manapi::loop_thread::eventloop() MANAPICORE_NOEXCEPT {
    return this->m_eventloop;
}

const manapi::rt::shared_worker_pool& manapi::loop_thread::worker_pool() {
    return this->m_taskpool;
}

const std::shared_ptr<manapi::timer_pool> & manapi::loop_thread::timer_pool() MANAPICORE_NOEXCEPT {
    return this->m_timer_pool;
}

const manapi::rt::shared_event_task_pool & manapi::loop_thread::task_pool() MANAPICORE_NOEXCEPT {
    return this->m_eventloop->task_pool();
}

const std::shared_ptr<manapi::logger> & manapi::loop_thread::logger() MANAPICORE_NOEXCEPT {
    return this->m_logger;
}

const manapi::rt::shared_allocator & manapi::loop_thread::allocator() MANAPICORE_NOEXCEPT {
    return this->m_allocator;
}

manapi::future<> manapi::loop_thread::stop() {
    using promise = manapi::rt::promise_sync<void>;
    co_await promise ( [this] (promise::resolve_t resolve) -> void {
        manapi::stop_token token ([resolve = std::move(resolve)] ()
                                      -> void { resolve (); });
        this->send_stop( token );
    } );
}

manapi::runtime::runtime(rt::shared_event_loop eventloop, rt::shared_worker_pool taskpool, rt::shared_timer_pool timer_pool, rt::shared_logger logger)
    : loop_thread(std::move(eventloop), std::move(taskpool), std::move(timer_pool), std::move(logger))  {

}

manapi::status_or<manapi::rt::shared_runtime> manapi::runtime::create(std::size_t threadnum) MANAPICORE_NOEXCEPT {
    /* drop any stale thread-local runtime from a previous create/run first:
     * on every failure path below the caller must observe runtime_exists() == false */
    manapi::runtime::current(nullptr);

    try {
        auto logger = std::make_shared<manapi::logger>();
        auto taskpool = std::make_shared<manapi::worker_pool>(threadnum);
        auto timer_pool_res = manapi::timer_pool::create();
        if (!timer_pool_res) {
            return std::move(timer_pool_res).err();
        }
        auto timer_pool = timer_pool_res.unwrap();

        /* Main Event Loop */
        auto w = manapi::event_loop::create(0, taskpool, timer_pool, logger);
        if (!w) {
            return std::move(w).err();
        }
        auto eventloop = w.unwrap();

        auto ctx = std::shared_ptr<runtime> (new runtime (std::move(eventloop), taskpool, timer_pool, logger));

        manapi::runtime::current(ctx);

        return ctx;
    }
    catch (std::bad_alloc const &e) {
        manapi_log_error("%s due to %s", "ctx:create failed due to out of memory", e.what());
        manapi::runtime::current(nullptr);
        return status_resource_exhausted("ctx:create failed due to out of memory");
    }
    catch (std::exception const &e) {
        manapi_log_error("%s due to %s", "ctx:create failed", e.what());
        manapi::runtime::current(nullptr);
        return status_internal("ctx:create failed");
    }
    catch (...) {
        manapi_log_error("%s", "ctx:create failed with unknown exception");
        manapi::runtime::current(nullptr);
        return status_internal("ctx:create failed with unknown exception");
    }
}

manapi::status manapi::runtime::run(std::size_t loops, run_flags pflags, std::function<void(std::function<void()> bind)> callback) MANAPICORE_NOEXCEPT {
    auto ctx = this->shared_from_this();
    if (!ctx) return manapi::status_not_found("runtime:not found");

    manapi::ev::shared_async w_waits {nullptr};
    manapi::status res;
    std::shared_ptr<std::atomic<std::size_t>> loops_active;
    bool pool_started = false;

    /* guaranteed shutdown: the worker pool must always be stopped and joined,
     * otherwise the runtime destruction hits joinable std::threads (terminate) */
    auto shutdown_pool = [ctx, &w_waits, &res, &loops_active] () -> void {
        try {
            if (loops_active && loops_active->load() && w_waits) {
                w_waits->ref();
            }

            // notify worker event loops
            for (auto &p : ctx->m_loops) {
                if (!p) continue;
                int rhs;
                auto &pev = p->eventloop();
                if (pev->m_data->m_interrupted_watcher && (rhs = pev->m_data->m_interrupted_watcher->send())) {
                    manapi_log_error(manapi::ev::strerror(rhs));
                }
            }

            ctx->m_taskpool->stop();

            ctx->m_eventloop->stop_watcher(std::move(w_waits));

            ctx->m_timer_pool->stop();

            ctx->m_eventloop->wait_all(true);

            ctx->m_timer_pool->stop();

            ctx->eventloop()->m_data->m_task_pool->stop();
            ctx->eventloop()->m_data->m_task_pool->join();

            ctx->m_taskpool->join();
        }
        catch (...) {
            manapi_log_error("%s", "ctx:run shutdown failed with unknown exception");
        }
    };

    try {

        if (loops > ctx->m_taskpool->size()) {
            loops = ctx->m_taskpool->size();
            manapi_log_info("not enough threads for the additional event loops. Reducing to %zu", ctx->m_taskpool->size());
        }

        ctx->m_loops.resize(ctx->m_taskpool->size());

        for (std::size_t i = 0; i < ctx->m_taskpool->size(); ++i) {
            int flags = 0;
            if ( i >= loops ) flags |= manapi::event_loop::FLAG_WORKER_THREAD;

            auto timer_pool_res = manapi::timer_pool::create();
            if (!timer_pool_res) {
                auto err = std::move(timer_pool_res).err();
                err.log();
                ctx->m_loops.clear();
                manapi::runtime::current(nullptr);
                return err;
            }
            auto timer_pool = timer_pool_res.unwrap();

            auto eventloop_res = manapi::event_loop::create(flags, ctx->m_taskpool, timer_pool, ctx->m_logger);
            if (!eventloop_res) {
                auto err = std::move(eventloop_res).err();
                err.log();
                ctx->m_loops.clear();
                manapi::runtime::current(nullptr);
                return err;
            }
            auto eventloop = eventloop_res.unwrap();

            ctx->m_loops[i] = std::make_shared<loop_thread> (eventloop, ctx->m_taskpool, timer_pool, ctx->m_logger);
        }

        manapi::runtime::current(ctx);

        manapi::init_tools::ssl_library_init();
        manapi::init_tools::ev_library_init();
        manapi::init_tools::curl_library_init();

        loops_active = std::make_shared<std::atomic<std::size_t>>(ctx->m_taskpool->size());

        std::function<void()> bind_cb = [ctx] () -> void {
            auto st = ctx->start();
            if (!st) manapi_log_error (st.msg().data());
            ctx->m_timer_pool->stop();
            ctx->m_eventloop->wait_all(false);
        };

        ctx->m_taskpool->start();
        pool_started = true;

        ctx->m_taskpool->for_all_threads([&, i = (std::size_t)(0)] (worker_pool::worker_thread *v) mutable
            -> void {
                
            v->append_task ([callback, thr = ctx->m_loops[i++], w_waits, loops_active] ()
                -> void {
                std::function<void()> bind_cb = [thr]() -> void {
                    auto st = thr->start();
                    if (!st) manapi_log_error (st.msg().data());
                    thr->timer_pool()->stop();
                    thr->eventloop()->wait_all(false);
                };

                loop_thread::current(thr);

                manapi::init_tools::ssl_library_init();
                manapi::init_tools::ev_library_init();
                manapi::init_tools::curl_library_init();

                try {
                    if (thr->eventloop()->is_worker()) {
                        bind_cb();
                    } else {
                        callback(std::move(bind_cb));
                    }
                }
                catch (manapi::exception const &e) {
                    manapi_log_error("worker thread: unexpected exception with error code %d: %s", static_cast<int>(e.errc()), e.what());
                }
                catch (std::exception const &e) {
                    manapi_log_error("worker thread: unexpected exception: %s", e.what());
                }
                catch (...) {
                    manapi_log_error("worker thread: unknown non-standard exception");
                }

                thr->timer_pool()->stop();
                thr->eventloop()->wait_all(true);

                thr->timer_pool()->stop();

                thr->eventloop()->m_data->m_task_pool->stop();
                thr->eventloop()->m_data->m_task_pool->join();

                manapi::runtime::current(nullptr);

                clear_tools::clear_thread_all();

                loops_active->fetch_sub(1);

                int rhs;
                if (w_waits && (rhs = w_waits->send())) {
                    manapi_log_error ("%s failed due to %s", "ctx:fatal error runtime", ev::strerror(rhs));
                }
            });
        });

        auto st = manapi::rt::current()->timer_pool()->append_interval_sync(15 * 60 * 1000,
            [] (const manapi::timer &) -> void {
            manapi::rt::current()->allocator()->clear();
        });

        if (!st) {
            manapi_log_error("%s", st.message().data());
        }

        if (loops_active->load()) {
            w_waits = ctx->m_eventloop->create_watcher_async(
                    [&loops_active] (const manapi::ev::shared_async &w) mutable -> void {
                        if (!loops_active->load()) { w->unref(); }
                    }).unwrap();

            w_waits->unref();
        }

        if (!(pflags & RUN_FLAG_NO_INTERRUPT_HANDLER))
            ctx->m_eventloop->setup_handle_interrupt();

        /* user callback: an exception here (even when bind() was never called)
         * must NOT skip the shutdown sequence below */
        try {
            callback(std::move(bind_cb));
        }
        catch (std::bad_alloc const &e) {
            res = manapi::status_resource_exhausted("ctx:user callback failed due to out of memory");
            manapi_log_error("%s due to %s", res.msg().data(), e.what());
        }
        catch (manapi::exception const &e) {
            res = manapi::status(static_cast<manapi::errc>(e.errc()), e.what());
            manapi_log_error("ctx:user callback failed with error code %d: %s", static_cast<int>(e.errc()), e.what());
        }
        catch (std::exception const &e) {
            res = manapi::status_internal("ctx:user callback failed", e.what());
            manapi_log_error("%s due to %s", "ctx:user callback failed", e.what());
        }
        catch (...) {
            res = manapi::status_internal("ctx:user callback failed with unknown exception");
            manapi_log_error("%s", res.msg().data());
        }
    }
    catch (std::bad_alloc const &) {
        res = manapi::status_resource_exhausted("ctx:run failed due to out of memory");
        manapi_log_error("%s", res.msg().data());
    }
    catch (manapi::exception const &e) {
        res = manapi::status(static_cast<manapi::errc>(e.errc()), e.what());
        manapi_log_error("%s due to %s", "ctx:run failed", e.what());
    }
    catch (std::exception const &e) {
        res = manapi::status_internal("ctx:run failed", e.what());
        manapi_log_error("%s due to %s", "ctx:run failed", e.what());
    }
    catch (...) {
        res = manapi::status_internal("ctx:run failed with unknown exception");
        manapi_log_error("%s", res.msg().data());
    }

    /* guaranteed shutdown: runs on every path once the pool was started */
    if (pool_started) {
        shutdown_pool();
    }

    manapi::runtime::current(nullptr);

    return res;
}

manapi::status manapi::runtime::run(std::size_t loops, std::function<void(std::function<void()> bind)> callback) MANAPICORE_NOEXCEPT {
    return this->run(loops, manapi::runtime::RUN_FLAG_DEFAULT, std::move(callback));
}

void manapi::runtime::run(std::function<void(std::function<void()> bind)> callback) {
    this->run(0, std::move(callback));
}

void manapi::runtime::set_fs_threadpool_size(std::size_t cnt) MANAPICORE_NOEXCEPT {
    auto s = std::to_string(cnt);
    if (auto rhs = uv_os_setenv("UV_THREADPOOL_SIZE", s.data())) {
        manapi_log_trace("%s failed due to %s", "ctx:set UV_THREADPOOL_SIZE", ev::strerror(rhs));
    }
}

std::unique_ptr<manapi::sigset_t> manapi::runtime::blocked_signals() MANAPICORE_NOEXCEPT {
    auto blocked_signals = std::make_unique<manapi::sigset_t>();
#if defined (__unix__) || defined(__APPLE__)
    sigemptyset(blocked_signals.get());
    sigaddset(blocked_signals.get(), SIGPIPE);
    pthread_sigmask(SIG_BLOCK, blocked_signals.get(), nullptr);
#endif
    return std::move(blocked_signals);
}

manapi::sigset_t *manapi::runtime::block_signals () MANAPICORE_NOEXCEPT {
    return manapi::runtime::m_gbs.get();
}

void manapi::runtime::block_signals(std::unique_ptr<manapi::sigset_t> n) MANAPICORE_NOEXCEPT {
    manapi::runtime::m_gbs = std::move(n);
}

const manapi::rt::shared_loop_thread &manapi::rt::current() MANAPICORE_NOEXCEPT {
    assert(manapi::runtime_exists() && "runtime doesn't exist in that thread");
    return manapi::rt::try_current();
}

const std::shared_ptr<manapi::event_loop> & manapi::rt::eventloop() MANAPICORE_NOEXCEPT {
    return manapi::rt::current()->eventloop();
}

const std::shared_ptr<manapi::timer_pool> & manapi::rt::timer_pool() MANAPICORE_NOEXCEPT {
    return manapi::rt::current()->timer_pool();
}

const std::shared_ptr<manapi::event_task_pool> & manapi::rt::task_pool() MANAPICORE_NOEXCEPT {
    return manapi::rt::current()->task_pool();
}

const manapi::rt::shared_worker_pool & manapi::rt::worker_pool() MANAPICORE_NOEXCEPT {
    return manapi::rt::current()->worker_pool();
}

const std::shared_ptr<manapi::allocator>& manapi::rt::allocator() MANAPICORE_NOEXCEPT {
    return manapi::rt::current()->allocator();
}

const std::shared_ptr<manapi::logger> & manapi::rt::log() MANAPICORE_NOEXCEPT {
    return manapi::rt::current()->logger();
}

manapi::runtime::~runtime() = default;

manapi::status_or<std::shared_ptr<manapi::runtime>> manapi::runtime::create() MANAPICORE_NOEXCEPT {
    return runtime::create(std::thread::hardware_concurrency());
}

void manapi::rt::internal::run_prepare_error_(std::exception_ptr err) MANAPICORE_NOEXCEPT {
    try {
        int errnum = manapi::ERR_OK;
        char errmsg[256];
        std::size_t errmsg_size = sizeof (errmsg);

        manapi::extract_exception_ptr(std::move(err), &errnum, errmsg, &errmsg_size);
        manapi_log_error("ctx: unhandled exception: %d, %.*s", errnum, errmsg_size, errmsg);
    }
    catch (std::exception const &ex) {
        manapi_log_error("%s due to %s", "logger failed", ex.what());
    }
}


void manapi::rt::internal::run_prepare_std_exception_(std::exception const &e) MANAPICORE_NOEXCEPT {
    manapi_log_error("ctx: unhandled exception: %d, %s", ERR_UNKNOWN, e.what());
}


void manapi::rt::internal::run_prepare_manapi_exception_(manapi::exception &e) MANAPICORE_NOEXCEPT {
    manapi_log_error("ctx: unhandled exception: %d, %s", static_cast<int>(e.errc()), e.what());
}


