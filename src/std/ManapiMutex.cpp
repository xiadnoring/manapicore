#include "std/ManapiMutex.hpp"
#include "std/ManapiContext.hpp"
#include "ManapiThreadPool.hpp"

struct manapi::rt::mutex::mutex_promise {
    mutex *parent;
    manapi::cancel_token *cancellation;
    std::coroutine_handle<> handle;
    std::size_t pos;

    bool await_ready () MANAPICORE_NOEXCEPT;

    void await_resume () MANAPICORE_NOEXCEPT;

    void await_suspend (std::coroutine_handle<> handle);
};

bool manapi::rt::mutex::mutex_promise::await_ready() MANAPICORE_NOEXCEPT {
    return false; }

void manapi::rt::mutex::mutex_promise::await_resume() MANAPICORE_NOEXCEPT {
    if (this->cancellation) {
        this->cancellation->disable();
    }
}

void manapi::rt::mutex::mutex_promise::await_suspend(std::coroutine_handle<> handle) {
    if (this->parent->m_own) {
        this->handle = handle;
        this->pos = this->parent->m_stack.size();
        try {
            if (this->cancellation) {
                this->cancellation->cancel_callback(
                    [this] () -> void {
                    assert(!this->parent->m_stack.empty());
                    std::swap(this->parent->m_stack[this->pos], this->parent->m_stack.back());
                    std::swap(this->parent->m_stack[this->pos]->pos, this->parent->m_stack.back()->pos);

                    this->parent->unlock();
                });
            }

            this->parent->m_stack.push_back(this);
        }
        catch (...) {
            this->await_resume();
            std::rethrow_exception(std::current_exception());
        }
    }
    else {
        this->parent->m_own = true;
        rt::coro_resume(handle);
    }
}

manapi::rt::mutex_locker::mutex_locker(mutex *mx) : mx(mx) {
}

manapi::rt::mutex_locker::mutex_locker(mutex_locker &&n) MANAPICORE_NOEXCEPT {
    this->mx = n.mx;
    n.mx = nullptr;
}

manapi::rt::mutex_locker & manapi::rt::mutex_locker::operator=(mutex_locker &&n) MANAPICORE_NOEXCEPT {
    this->mx = n.mx;
    n.mx = nullptr;
    return *this;
}

manapi::rt::mutex_locker::~mutex_locker() {
    this->call();
}

void manapi::rt::mutex_locker::call() MANAPICORE_NOEXCEPT {
    if (this->mx) {
        this->mx->unlock();
    }
}

void manapi::rt::mutex_locker::disable() MANAPICORE_NOEXCEPT {
    this->mx = nullptr;
}

manapi::rt::mutex_locker::mutex_locker() : mx(nullptr) {}

manapi::rt::mutex::mutex() {
    this->m_own = false;
}


manapi::rt::mutex::mutex(mutex &&n) MANAPICORE_NOEXCEPT {
    this->m_own = std::exchange(n.m_own, false);
    this->m_stack = std::move(n.m_stack);
}

manapi::rt::mutex & manapi::rt::mutex::operator=(mutex &&n) MANAPICORE_NOEXCEPT {
    this->m_own = std::exchange(n.m_own, false);
    this->m_stack = std::move(n.m_stack);
    return *this;
}

manapi::future<void> manapi::rt::mutex::lock() {
    co_await mutex_promise {this, nullptr};
    co_return;
}

manapi::future<bool> manapi::rt::mutex::lock(manapi::cancel_token cancellation) {
    co_await mutex_promise {this, &cancellation};
    co_return !cancellation.is_cancelled();
}

bool manapi::rt::mutex::try_to_lock() MANAPICORE_NOEXCEPT {
    if (this->m_own) { return false; }
    this->m_own = true;
    return true;
}

void manapi::rt::mutex::unlock() MANAPICORE_NOEXCEPT {
    if (!this->m_own) {
        return;
    }
    if (this->m_stack.empty()) {
        this->m_own = false;
        return;
    }

    auto promise = this->m_stack.back();
    this->m_stack.pop_back();

    manapi::rt::current()->etaskpool()->append_task(promise->handle);
}

manapi::future<manapi::rt::mutex_locker> manapi::rt::mutex::lock_guard()  {
    co_await this->lock();
    co_return rt::mutex_locker{this};
}

manapi::future<manapi::status_or<manapi::rt::mutex_locker>> manapi::rt::mutex::lock_guard(manapi::cancel_token cancellation) {
    if (co_await this->lock(std::move(cancellation)))
        co_return rt::mutex_locker{this};
    co_return manapi::status_cancelled("mutex:lock_guard cancelled");
}

std::size_t manapi::rt::mutex::waiting() const MANAPICORE_NOEXCEPT {
    return this->m_own + this->m_stack.size();
}

manapi::rt::mutex::~mutex() {
    /* unlock everything ! */
    if (!this->m_stack.empty())
        this->unlock();
}