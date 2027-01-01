#include <manapicore/rt/ManapiStopToken.hpp>
#include <manapicore/log/ManapiDebug.hpp>
#include <manapicore/ManapiErrors.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>

#include <manapicore/rt/ManapiRuntime.hpp>

#include <cassert>
#include <utility>
#include <functional>

struct manapi::stop_token::data_t {
    std::move_only_function<void()> fin_cb;
    manapi::stop_token next;
    std::size_t deps;
    int flags;
};

static int manapi__stop_token_ref (manapi::stop_token::data_t *a) MANAPICORE_NOEXCEPT {
    if (a) {
        a->deps++;
        return manapi::ERR_OK;
    }
    return manapi::ERR_NOT_FOUND;
}

static void manapi__stop_token_unref (manapi::stop_token::data_t *&a) MANAPICORE_NOEXCEPT {
    if (a && !--a->deps) {
        if (!!a->fin_cb) {
            if (a->flags & manapi::STOP_TOKEN_FLAG_IMMEDIATELY_CALL) {
                a->fin_cb ();
            }
            else {
                auto &pool = manapi::rt::task_pool();
                pool->release_tasks(manapi::TASK_TYPE_FUNC, 1);
                pool->append_task(std::move(a->fin_cb));
            }
        }

        delete std::exchange(a, nullptr);
    }
}

static void manapi__stop_token_reset (manapi::stop_token::data_t *&a, manapi::stop_token::data_t *b) MANAPICORE_NOEXCEPT {
    manapi__stop_token_ref(b);
    manapi__stop_token_unref (a);

    a = b;
}

manapi::stop_token::stop_token() {
    this->m_data = nullptr;
}

manapi::stop_token::stop_token(std::move_only_function<void()> fin_cb, int flags) {
    std::unique_ptr<manapi::stop_token::data_t> z (new manapi::stop_token::data_t ());
    z->deps = 1;
    z->fin_cb = std::forward<decltype(fin_cb)>(fin_cb);
    z->flags = flags;

    if (!(z->flags & STOP_TOKEN_FLAG_IMMEDIATELY_CALL)) {
        manapi::rt::task_pool()->reserve_tasks(manapi::TASK_TYPE_FUNC, 1);
    }

    this->m_data = z.release();
}

manapi::stop_token::~stop_token() {
    ::manapi__stop_token_reset (this->m_data, nullptr);
}

manapi::stop_token::stop_token(manapi::stop_token &&n) MANAPICORE_NOEXCEPT {
    this->m_data = n.m_data;
    n.m_data = nullptr;
}

manapi::stop_token &manapi::stop_token::operator=(manapi::stop_token &&n) MANAPICORE_NOEXCEPT {
    if (this != &n) {
        ::manapi__stop_token_reset (this->m_data, n.m_data);
        n.reset();
    }
    return *this;
}

manapi::stop_token::stop_token(const manapi::stop_token &n) MANAPICORE_NOEXCEPT {
    this->m_data = n.m_data;
    manapi__stop_token_ref (this->m_data);
}

manapi::stop_token &manapi::stop_token::operator=(const manapi::stop_token &n) MANAPICORE_NOEXCEPT {
    if (this != &n) {
        ::manapi__stop_token_reset (this->m_data, n.m_data);
    }
    return *this;
}

int manapi::stop_token::ref() MANAPICORE_NOEXCEPT {
    return manapi__stop_token_ref (this->m_data);
}

void manapi::stop_token::unref() MANAPICORE_NOEXCEPT {
    manapi__stop_token_unref(this->m_data);
}

void manapi::stop_token::reset() MANAPICORE_NOEXCEPT {
    ::manapi__stop_token_reset (this->m_data, nullptr);
}

std::size_t manapi::stop_token::count() const MANAPICORE_NOEXCEPT {
    if (this->m_data)
        return this->m_data->deps;

    return 0;
}

manapi::stop_token *manapi::stop_token::next(const manapi::stop_token &token) MANAPICORE_NOEXCEPT {
    if (this->m_data) {
        if (token.m_data) {
            assert(!this->m_data->next);
            this->m_data->next = token;
            return &this->m_data->next;
        }

        return this;
    }
    return nullptr;
}

void manapi::stop_token::clear() MANAPICORE_NOEXCEPT {
    if (this->m_data)
        this->m_data->fin_cb = nullptr;
}

manapi::stop_token::operator bool() const MANAPICORE_NOEXCEPT {
    return !!this->m_data;
}


