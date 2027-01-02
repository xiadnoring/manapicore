/**
 * OOM / exception injection tests for runtime::create / runtime::run.
 *
 * Contract under test:
 *   - on ANY failure (out of memory, user callback exception) the function
 *     returns a status (never std::terminate, never an escaping exception),
 *     ALL resources are freed and control returns to the caller quickly;
 *   - after a failure the runtime is fully unusable-but-clean:
 *     runtime_exists() == false and a new run() works.
 */
#include <atomic>
#include <new>
#include <stdexcept>
#include <cstdlib>
#include <random>

#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>

#include "./utest.h"
#include "./tools.hpp"

/* --------------------- allocation failure injection -------------------- */

static std::atomic<std::size_t> g_alloc_count{0};
static std::atomic<bool> g_fail_inject{false};
static std::atomic<std::size_t> g_fail_at{0};   // fail on this allocation number
static std::atomic<bool> g_fired{false};        // injection actually triggered

void *operator new (std::size_t size) {
    // Windows Debug: basic_string() noexcept constructor allocates 16 bytes
    if (g_fail_inject.load(std::memory_order_relaxed) && size != 16) {
        auto n = g_alloc_count.fetch_add(1, std::memory_order_relaxed) + 1;
        if (n == g_fail_at.load(std::memory_order_relaxed)) {
            g_fired.store(true, std::memory_order_relaxed);
            throw std::bad_alloc();
        }
    }
    void *p = std::malloc(size);
    if (!p) throw std::bad_alloc();
    return p;
}

void *operator new[] (std::size_t size) { return ::operator new(size); }
void operator delete (void *p) noexcept { std::free(p); }
void operator delete[] (void *p) noexcept { std::free(p); }
void operator delete (void *p, std::size_t) noexcept { std::free(p); }
void operator delete[] (void *p, std::size_t) noexcept { std::free(p); }

struct fail_injection_t {
    explicit fail_injection_t(std::size_t fail_at) {
        g_alloc_count.store(0);
        g_fired.store(false);
        g_fail_at.store(fail_at);
        g_fail_inject.store(true);
    }
    ~fail_injection_t() { g_fail_inject.store(false); }
};

/* ------------------------------ tests --------------------------------- */

UTEST(oom, create_returns_error_on_any_alloc_fail) {
    // fail the k-th allocation during create(); k sweeps the whole setup path
    for (std::size_t k = 1; k <= 40; k++) {
        fail_injection_t inject(k);

        auto ctx = manapi::runtime::create(0);

        if (g_fired.load()) {
            // contract: a status is returned, no exception escapes, no terminate
            ASSERT_FALSE(ctx.ok());
            // contract: no global state leaked
            ASSERT_FALSE(manapi::runtime_exists());
        }
        // for k beyond the allocation count create() simply succeeds — also fine
    }

    // contract: after all the failures a normal create still works
    {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());
    }
}

UTEST(oom, create_error_code_is_resource_exhausted) {
    // early failures are pure bad_alloc -> RESOURCE_EXHAUSTED
    for (std::size_t k = 1; k <= 10; k++) {
        fail_injection_t inject(k);
        auto ctx = manapi::runtime::create(0);
        if (g_fired.load()) {
            if (ctx.code() != manapi::ERR_RESOURCE_EXHAUSTED) {
                printf("DEBUG: k=%zu code=%d msg=%s\n", k, (int)ctx.code(), ctx.message().data());
            }
            ASSERT_TRUE(ctx.code() == manapi::ERR_RESOURCE_EXHAUSTED);
        }
    }
}

UTEST(oom, run_returns_error_on_alloc_fail_in_setup) {
    // fail the k-th allocation inside run() SETUP (before the event loop runs);
    // injection is disabled as soon as the user callback starts, because an
    // exception unwinding through libuv's C frames (uv_run) is out of contract
    for (std::size_t k = 1; k <= 15; k++) {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());

        g_alloc_count.store(0);
        g_fired.store(false);
        g_fail_at.store(k);
        g_fail_inject.store(true);
        std::atomic<bool> fired_in_setup{false};

        auto st = ctx.unwrap()->run(0, [&](std::function<void()> bind) {
            fired_in_setup.store(g_fired.load());
            g_fail_inject.store(false); // stop injection: loop is running now
            // do NOT run the loop: this test targets the setup phase only
        });

        // contract: no hang, no terminate; critical setup failures return an error
        // (a failed non-critical timer append is logged and skipped — valid degradation)
        if (fired_in_setup.load() && !st.ok()) {
            ASSERT_TRUE(st.code() == manapi::ERR_RESOURCE_EXHAUSTED);
        }

        // contract: runtime is cleanly shut down after run
        ASSERT_FALSE(manapi::runtime_exists());
    }
}

UTEST(oom, exception_in_user_callback_std) {
    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    auto st = ctx.unwrap()->run(0, [](std::function<void()> bind) -> void {
        (void) bind; // bind is NEVER called
        throw std::runtime_error("boom");
    });

    // contract: error is returned, not propagated; shutdown completed
    ASSERT_FALSE(st.ok());
    ASSERT_FALSE(manapi::runtime_exists());
}

UTEST(oom, exception_in_user_callback_manapi) {
    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    auto st = ctx.unwrap()->run(0, [](std::function<void()> bind) -> void {
        (void) bind;
        throw manapi::exception(manapi::ERR_INVALID_ARGUMENT, "boom");
    });

    ASSERT_FALSE(st.ok());
    ASSERT_TRUE(st.code() == manapi::ERR_INVALID_ARGUMENT);
    ASSERT_FALSE(manapi::runtime_exists());
}

UTEST(oom, exception_in_user_callback_non_std) {
    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    auto st = ctx.unwrap()->run(0, [](std::function<void()> bind) -> void {
        (void) bind;
        throw 42; // non-standard exception
    });

    // contract: even a non-std exception must not escape / terminate
    ASSERT_FALSE(st.ok());
    ASSERT_FALSE(manapi::runtime_exists());
}

UTEST(oom, rerun_after_failure_works) {
    // contract: after a failed run() a new run() on a fresh runtime works
    {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());
        auto st = ctx.unwrap()->run(0, [](std::function<void()>) -> void { throw std::runtime_error("boom"); });
        ASSERT_FALSE(st.ok());
    }

    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    std::atomic<bool> ran{false};
    auto st = ctx.unwrap()->run(0, [&ran](std::function<void()> bind) -> void {
        manapi::rt::task_pool()->append_task([&ran] () -> void {
            ran.store(true);
            manapi::rt::eventloop()->send_stop(manapi::stop_token());
        });
        bind();
    });

    ASSERT_TRUE(st.ok());
    ASSERT_TRUE(ran.load());
}

UTEST(oom, normal_run_still_works) {
    // sanity: the reworked run() keeps the normal path intact
    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    std::atomic<bool> ran{false};
    auto st = ctx.unwrap()->run(0, [&ran](std::function<void()> bind) -> void {
        manapi::rt::task_pool()->append_task([&ran] () -> void {
            ran.store(true);
            manapi::rt::eventloop()->send_stop(manapi::stop_token());
        });
        bind();
    });

    ASSERT_TRUE(st.ok());
    ASSERT_TRUE(ran.load());
    ASSERT_FALSE(manapi::runtime_exists());
}

UTEST(oom, event_loop_create_direct_sweep) {
    // fail the k-th allocation DIRECTLY inside event_loop::create():
    // the ctor (make_unique<event_loop_data_t>), uv_loop_t + uv_loop_init,
    // curl/callback watchers, idle/prepare watchers, event_task_pool,
    // stop_token, interrupted watcher — every init stage must fail cleanly
    //
    // NOTE: a runtime context is required — timer_pool's dtor (invoked on the
    // failure paths) calls manapi::rt::eventloop()
    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    // prerequisites are created BEFORE any injection: their raw ctors may
    // throw and are not under test here
    auto taskpool = std::make_shared<manapi::worker_pool>(0);
    auto timer_pool_res = manapi::timer_pool::create();
    ASSERT_TRUE(timer_pool_res.ok());
    auto timer_pool = timer_pool_res.unwrap(); // unwrap MOVES — do it once
    auto logger = std::make_shared<manapi::logger>();

    for (std::size_t k = 1; k <= 60; k++) {
        fail_injection_t inject(k);

        auto res = manapi::event_loop::create(0, taskpool, timer_pool, logger);

        if (g_fired.load()) {
            // contract: a status is returned, RESOURCE_EXHAUSTED, no terminate
            if (res.code() != manapi::ERR_RESOURCE_EXHAUSTED) {
                printf("DIAG: k=%zu code=%d\n", k, (int)res.code());
            }
            ASSERT_FALSE(res.ok());
            ASSERT_TRUE(res.code() == manapi::ERR_RESOURCE_EXHAUSTED);
        }
    }

    // contract: global state (static m_events / m_stop_mx) is intact —
    // a new create works right after the failures (injection is OFF here)
    {
        auto ok_res = manapi::event_loop::create(0, taskpool, timer_pool, logger);
        ASSERT_TRUE(ok_res.ok());
    }
}

UTEST(oom, timer_pool_create_direct_sweep) {
    // fail the k-th allocation inside timer_pool::create()
    // NOTE: a runtime context is required — timer_pool's dtor calls
    // manapi::rt::eventloop()
    auto ctx = manapi::runtime::create(0);
    ASSERT_TRUE(ctx.ok());

    for (std::size_t k = 1; k <= 15; k++) {
        {
            fail_injection_t inject(k);

            auto res = manapi::timer_pool::create();

            if (g_fired.load()) {
                ASSERT_FALSE(res.ok());
                ASSERT_TRUE(res.code() == manapi::ERR_RESOURCE_EXHAUSTED);
            }
        }

        // contract: a new create works after the failure (injection is OFF here)
        ASSERT_TRUE(manapi::timer_pool::create().ok());
    }
}

UTEST(oom, worker_pool_ctor_start_sweep) {
    // fail the k-th allocation inside worker_pool ctor / start() (thread creation)
    for (std::size_t k = 1; k <= 15; k++) {
        fail_injection_t inject(k);

        std::unique_ptr<manapi::worker_pool> pool;
        try {
            pool = std::make_unique<manapi::worker_pool>(2);
            pool->start();
        }
        catch (...) {
            // contract: exception may escape the raw ctor/start (not status_or wrapped)
        }

        // contract: no matter what — stop + join must be safe and complete
        if (pool) {
            pool->stop();
            pool->join();
        }
    }
}

UTEST(oom, random_create_fault_injection) {
    // randomized sweep over runtime::create: a random allocation index fails
    std::mt19937 rng(20261231);
    std::uniform_int_distribution<std::size_t> dist(1, 60);

    for (int iter = 0; iter < 200; iter++) {
        fail_injection_t inject(dist(rng));

        auto ctx = manapi::runtime::create(0);

        if (g_fired.load()) {
            ASSERT_FALSE(ctx.ok());
            ASSERT_TRUE(ctx.code() == manapi::ERR_RESOURCE_EXHAUSTED);
            ASSERT_FALSE(manapi::runtime_exists());
        }
    }

    // contract: after all the failures a normal create still works
    ASSERT_TRUE(manapi::runtime::create(0).ok());
}

UTEST(oom, random_run_setup_fault_injection) {
    // randomized sweep over run() SETUP failures
    std::mt19937 rng(20270101);
    std::uniform_int_distribution<std::size_t> dist(1, 40);

    for (int iter = 0; iter < 200; iter++) {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());

        g_alloc_count.store(0);
        g_fired.store(false);
        g_fail_at.store(dist(rng));
        g_fail_inject.store(true);
        std::atomic<bool> fired_in_setup{false};

        auto st = ctx.unwrap()->run(0, [&](std::function<void()> bind) {
            fired_in_setup.store(g_fired.load());
            g_fail_inject.store(false); // loop is running now — out of contract
            (void) bind;
        });

        // the callback may never run (early setup failure) — always reset
        g_fail_inject.store(false);

        if (fired_in_setup.load() && !st.ok()) {
            ASSERT_TRUE(st.code() == manapi::ERR_RESOURCE_EXHAUSTED);
        }

        // contract: runtime is cleanly shut down after run
        ASSERT_FALSE(manapi::runtime_exists());
    }

    // contract: a normal run still works after all the failures
    {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());
        auto st = ctx.unwrap()->run(0, [](std::function<void()> bind) {
            manapi::rt::task_pool()->append_task([] () -> void {
                manapi::rt::eventloop()->send_stop(manapi::stop_token());
            });
            bind();
        });
        ASSERT_TRUE(st.ok());
    }
}

UTEST(oom, random_multiloop_fault_injection) {
    // failures during the creation of SEVERAL loops (2 main + 2 worker loops):
    // partially filled m_loops + the guaranteed shutdown_pool path
    std::mt19937 rng(20270202);
    std::uniform_int_distribution<std::size_t> dist(1, 80);

    for (int iter = 0; iter < 100; iter++) {
        auto ctx = manapi::runtime::create(4);
        ASSERT_TRUE(ctx.ok());

        g_alloc_count.store(0);
        g_fired.store(false);
        g_fail_at.store(dist(rng));
        g_fail_inject.store(true);
        std::atomic<bool> fired_in_setup{false};

        auto st = ctx.unwrap()->run(2, [&](std::function<void()> bind) {
            fired_in_setup.store(g_fired.load());
            g_fail_inject.store(false);
            (void) bind;
        });

        // the callback may never run (early setup failure) — always reset
        g_fail_inject.store(false);

        if (fired_in_setup.load() && !st.ok()) {
            ASSERT_TRUE(st.code() == manapi::ERR_RESOURCE_EXHAUSTED);
        }

        ASSERT_FALSE(manapi::runtime_exists());
    }

    ASSERT_TRUE(manapi::runtime::create(0).ok());
}

UTEST(oom, random_exception_type_in_callback) {
    // random exception types thrown from the user callback
    std::mt19937 rng(20270303);
    std::uniform_int_distribution<int> dist(0, 3);

    for (int iter = 0; iter < 100; iter++) {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());

        const int kind = dist(rng);
        auto st = ctx.unwrap()->run(0, [kind] (std::function<void()> bind) -> void {
            (void) bind;
            switch (kind) {
                case 0: throw std::bad_alloc();
                case 1: throw manapi::exception(manapi::ERR_INVALID_ARGUMENT, "boom");
                case 2: throw 42;
                default: throw std::runtime_error("boom");
            }
        });

        ASSERT_FALSE(st.ok());
        switch (kind) {
            case 0: ASSERT_TRUE(st.code() == manapi::ERR_RESOURCE_EXHAUSTED); break;
            case 1: ASSERT_TRUE(st.code() == manapi::ERR_INVALID_ARGUMENT); break;
            default: ASSERT_TRUE(st.code() == manapi::ERR_INTERNAL); break;
        }

        ASSERT_FALSE(manapi::runtime_exists());
    }
}

UTEST(oom, chaos_create_then_run) {
    // double fault: random k1 in create() + random k2 in run() on the same iteration;
    // even after both fail the third attempt must succeed
    std::mt19937 rng(20270404);
    std::uniform_int_distribution<std::size_t> dist(1, 40);

    for (int iter = 0; iter < 100; iter++) {
        {
            fail_injection_t inject(dist(rng));
            auto ctx = manapi::runtime::create(0);
            if (g_fired.load()) {
                ASSERT_FALSE(ctx.ok());
                ASSERT_FALSE(manapi::runtime_exists());
            }
        }

        {
            auto ctx = manapi::runtime::create(0);
            if (!ctx.ok()) { continue; } // create failed — nothing to run

            g_alloc_count.store(0);
            g_fired.store(false);
            g_fail_at.store(dist(rng));
            g_fail_inject.store(true);

            auto st = ctx.unwrap()->run(0, [&](std::function<void()> bind) {
                g_fail_inject.store(false);
                (void) bind;
            });

            // the callback may never run (early setup failure) — always reset
            g_fail_inject.store(false);

            // a failed non-critical timer append is logged and skipped — valid degradation
            if (g_fired.load() && !st.ok()) {
                ASSERT_TRUE(st.code() == manapi::ERR_RESOURCE_EXHAUSTED);
            }
            ASSERT_FALSE(manapi::runtime_exists());
        }
    }

    // contract: the third attempt succeeds
    {
        auto ctx = manapi::runtime::create(0);
        ASSERT_TRUE(ctx.ok());
        auto st = ctx.unwrap()->run(0, [](std::function<void()> bind) {
            manapi::rt::task_pool()->append_task([] () -> void {
                manapi::rt::eventloop()->send_stop(manapi::stop_token());
            });
            bind();
        });
        ASSERT_TRUE(st.ok());
    }
}

MANAPICORE_TESTS_MAIN

