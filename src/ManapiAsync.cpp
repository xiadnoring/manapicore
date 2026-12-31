#include "ManapiAsync.hpp"
#include "ManapiThreadPool.hpp"
#include "std/ManapiContext.hpp"
#include "ManapiInitTools.hpp"

struct current_data_t {
    std::size_t st_cnt = 0;
    std::size_t st_max = 15;
    std::shared_ptr<manapi::loop_thread> loop_thread;
    std::coroutine_handle<> root;

    ~current_data_t () {
        if (this->root) {
            manapi_log_trace("current coroutine_handle is alive");
        }
    }
};


#ifdef _WIN32
__declspec(dllexport)
#else
__attribute__((visibility("default")))
#endif
::current_data_t &current_ctxasync () {
    thread_local ::current_data_t ctxasync;
    return ctxasync;
}

void manapi::init_tools::max_coro_stack(std::size_t sz) MANAPICORE_NOEXCEPT {
    current_ctxasync().st_max = sz;
}

void manapi::loop_thread::current(std::shared_ptr<loop_thread> ctx) MANAPICORE_NOEXCEPT {
    current_ctxasync().loop_thread = std::move(ctx);
}

const std::shared_ptr<manapi::loop_thread> & manapi::rt::try_current() MANAPICORE_NOEXCEPT {
    return current_ctxasync().loop_thread;
}

bool manapi::context_exists() MANAPICORE_NOEXCEPT {
    return !!current_ctxasync().loop_thread;
}

std::size_t manapi::rt::internal::current_stack_cnt_crt () MANAPICORE_NOEXCEPT {
    return current_ctxasync().st_cnt;
}

void manapi::rt::internal::current_stack_cnt_set (std::size_t cnt) MANAPICORE_NOEXCEPT {
    current_ctxasync().st_cnt = cnt;
}

std::size_t manapi::rt::internal::max_stack_depth_crt () MANAPICORE_NOEXCEPT {
    return current_ctxasync().st_max;
}

bool manapi::rt::internal::future_final_awaiter_ready() MANAPICORE_NOEXCEPT {
    return false;
}

void manapi::rt::internal::future_awaiter_suspend(promise_base_future *promise, const std::coroutine_handle<> &handle, const std::coroutine_handle<> &waiting) {
    promise->m_waiting = waiting;

    auto current_stack_cnt_ = manapi::rt::internal::current_stack_cnt_crt ();
    if (current_stack_cnt_ >= rt::internal::max_stack_depth_crt()) {
        auto &ctx = manapi::rt::try_current();
        if (ctx) { ctx->etaskpool()->append_task( handle ); }

        return;
    }

    manapi::rt::internal::current_stack_cnt_set (current_stack_cnt_ + 1);
    rt::coro_resume(handle);
    manapi::rt::internal::current_stack_cnt_set (current_stack_cnt_);
}

manapi::rt::internal::promise_base_future::promise_base_future() = default;

manapi::rt::internal::promise_base_future::~promise_base_future() = default;

void manapi::rt::internal::promise_base_future::unhandled_exception() {
    this->m_exception = std::current_exception();
}

std::coroutine_handle<> manapi::rt::internal::promise_base_future::final_awaiter_suspend() MANAPICORE_NOEXCEPT {
    auto waiting = std::exchange(this->m_waiting, nullptr);
    if (!waiting)
        waiting = std::noop_coroutine();
    this->run_finish_cb();
    return waiting;
}

std::suspend_always manapi::rt::internal::promise_base_future::initial_suspend() {
    return {};
}

manapi::rt::internal::promise<void>::promise() : manapi::rt::internal::promise_base_future () {

}

manapi::rt::internal::promise<void>::promise(promise &&n) MANAPICORE_NOEXCEPT : promise_base_future(std::forward<decltype(n)>(n)) {

}

manapi::rt::internal::promise<void>::~promise() = default;

void manapi::rt::internal::promise<void>::return_void() {

}

void manapi::rt::internal::promise<void>::run_finish_cb() MANAPICORE_NOEXCEPT {
    if (this->m_finish_cb) {
        this->m_finish_cb (std::move(this->m_exception));
    }
}

manapi::rt::internal::final_awaiter<void> manapi::rt::internal::promise<void>::promise::final_suspend() MANAPICORE_NOEXCEPT {
    return {};
}

manapi::future<> manapi::rt::internal::promise<void>::promise::get_return_object()  {
    return future<void>{ std::coroutine_handle<promise>::from_promise(*this) };
}


void manapi::rt::coro_resume(std::coroutine_handle<> handle) {
    assert(handle);
    auto &z = current_ctxasync();

    if (z.root) {
        handle.resume();
    }
    else {
        try {
            handle.resume();

            if (z.root) {
                std::exchange(z.root, nullptr).destroy();
            }
        }
        catch (std::exception const &) {
            if (z.root) {
                std::exchange(z.root, nullptr).destroy();
            }

            std::rethrow_exception(std::current_exception());
        }
    }
}

void manapi::rt::coro_finish(std::coroutine_handle<> handle) MANAPICORE_NOEXCEPT {
    assert(!current_ctxasync().root);
    current_ctxasync().root = handle;
}
