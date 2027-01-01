#include <memory>

#include <manapicore/rt/ManapiTimer.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiCancelToken.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include "../detail/ManapiUtils.hpp"

enum manapi__cancel_token_status_flags {
    MANAPI__CTOKEN_FLAG_CANCEL = 0x1,
    MANAPI__CTOKEN_FLAG_DISABLED = 0x2,
    MANAPI__CTOKEN_FLAG_ASK_CANCEL = 0x4,
};

struct manapi::cancel_token_data_t {
    int status;
    manapi::timer timeout_struct;
    std::move_only_function<void()> cancel_sync_callback;
    manapi::chain<cancel_token> unites;
    manapi::chain<cancel_token>::iterator it = nullptr;
    cancel_token_data_t *parent;

    ~cancel_token_data_t () {
        if (this->cancel_sync_callback) manapi::rt::task_pool()->release_tasks( manapi::TASK_TYPE_FUNC, 1 );
    }
};

static void manapi__cancel_token_stop_timeout( std::shared_ptr<manapi::cancel_token_data_t> m_data) MANAPICORE_NOEXCEPT {
    if (m_data->timeout_struct) {
        m_data->timeout_struct.stop();
        m_data->timeout_struct = nullptr;
    }
}

static void manapi__cancel_token_cancel( std::shared_ptr<manapi::cancel_token_data_t> m_data) MANAPICORE_NOEXCEPT {
    manapi__cancel_token_stop_timeout(m_data);

    if (m_data->cancel_sync_callback) {
        auto cb = std::move(m_data->cancel_sync_callback);
        m_data->cancel_sync_callback=nullptr;
        manapi::rt::task_pool()->release_tasks( manapi::TASK_TYPE_FUNC, 1 );
        if (!(m_data->status & MANAPI__CTOKEN_FLAG_DISABLED)) {
            manapi::rt::task_pool()->append_task(std::move(cb));
        }
    }

    while (!m_data->unites.empty()) {
        auto it = std::move(m_data->unites.back());
        m_data->unites.pop_back();

        auto &data = it.data();
        data->parent = nullptr;
        data->it = nullptr;

        it.cancel();
    }

}

static void manapi__cancel_token_send_async(const std::shared_ptr<manapi::cancel_token_data_t>& m_data) MANAPICORE_NOEXCEPT {
    if (m_data) {
        if (m_data->status & MANAPI__CTOKEN_FLAG_CANCEL) {
            manapi__cancel_token_cancel((m_data));
        }
    }
}


manapi::cancel_token::cancel_token(std::nullptr_t) {
    this->m_data = nullptr;
}

manapi::cancel_token::cancel_token() {
    this->m_data = std::make_shared<cancel_token_data_t>();
}

manapi::cancel_token manapi::cancel_token::unit(cancel_token cancellation) {
    if (cancellation) {
        cancel_token n;
        n.ask_cancel_callback();
        n.cancel_callback(std::move(cancellation));
        return std::move(n);
    }

    return {};
}

manapi::cancel_token manapi::cancel_token::sub() const {
    return manapi::cancel_token::unit(*this);
}

manapi::cancel_token::cancel_token(cancel_token &&n) MANAPICORE_NOEXCEPT {
    this->m_data = std::move(n.m_data);
}

manapi::cancel_token & manapi::cancel_token::operator=(cancel_token &&n) MANAPICORE_NOEXCEPT {
    this->m_data = std::move(n.m_data);
    return *this;
}

manapi::cancel_token::cancel_token(const cancel_token &n) {
    this->m_data = n.m_data;
}

manapi::cancel_token & manapi::cancel_token::operator=(const cancel_token &n) {
    this->m_data = n.m_data;
    return *this;
}

manapi::cancel_token::~cancel_token() {
    if (this->m_data) {
        std::size_t usage = 1;
        if (this->m_data->parent)
            usage++;

        assert(static_cast<std::size_t>(this->m_data.use_count()) >= usage);
        if (static_cast<std::size_t>(this->m_data.use_count()) == usage) {
            if (this->m_data->parent) {
                assert(this->m_data->it);

                this->m_data->parent->unites.erase(this->m_data->it);
                this->m_data->it = nullptr;
                this->m_data->parent = nullptr;
            }

            while (!this->m_data->unites.empty()) {
                auto it = std::move(this->m_data->unites.back());
                this->m_data->unites.pop_back();

                it.m_data->it = nullptr;
                it.m_data->parent = nullptr;
            }

            this->m_data->timeout_struct.stop();
            this->m_data.reset();
        }
    }
}

manapi::cancel_token::operator bool() const {
    return this->m_data != nullptr;
}

manapi::cancel_token &manapi::cancel_token::operator=(nullptr_t) {
    this->m_data = nullptr;
    return *this;
}

void manapi::cancel_token::reset() {
    this->m_data = std::make_shared<cancel_token_data_t>();
}

void manapi::cancel_token::cancel_callback (std::move_only_function<void()> callback) MANAPICORE_NOEXCEPT {
    if (this->m_data) {
        if (!this->m_data->cancel_sync_callback) manapi::rt::task_pool()->reserve_tasks( manapi::TASK_TYPE_FUNC, 1 );
        this->m_data->cancel_sync_callback = (std::move(callback));
    }
}

void manapi::cancel_token::cancel_callback(cancel_token cancellation) {
    if (this->m_data && cancellation) {
        if (this->m_data->parent) {
            assert(this->m_data);
            this->m_data->parent->unites.erase(this->m_data->it);
            this->m_data->parent = nullptr;
            this->m_data->it = nullptr;
        }

        if (cancellation.m_data->status & MANAPI__CTOKEN_FLAG_CANCEL) {
            /* already! BOOM! */
            this->ask_cancel_callback();
            this->m_data->status |= MANAPI__CTOKEN_FLAG_CANCEL;
        }
        else {

            this->ask_cancel_callback();

            cancellation.m_data->unites.push_back((*this));
            this->m_data->parent = cancellation.m_data.get();
            this->m_data->it = cancellation.m_data->unites.rbegin();
        }
    }
}

void manapi::cancel_token::cancel() MANAPICORE_NOEXCEPT {
    if (this->m_data) {
        if ((this->m_data->status & (MANAPI__CTOKEN_FLAG_CANCEL|MANAPI__CTOKEN_FLAG_DISABLED))) {
            return;
        }

        this->m_data->status |= MANAPI__CTOKEN_FLAG_CANCEL;

        manapi__cancel_token_send_async(this->m_data);
    }
}

void manapi::cancel_token::ask_cancel_callback() MANAPICORE_NOEXCEPT {
    if (this->m_data) {
        this->m_data->status |= MANAPI__CTOKEN_FLAG_ASK_CANCEL;
    }
}

bool manapi::cancel_token::is_cancelled() const MANAPICORE_NOEXCEPT {
    return this->m_data && (this->m_data->status & MANAPI__CTOKEN_FLAG_CANCEL);
}

manapi::status manapi::cancel_token::timeout(size_t timeout) MANAPICORE_NOEXCEPT {
    if (this->m_data) {
        if (timeout > 0) {
            try {
                auto handler = manapi::rt::current()->timer_pool()
                    ->append_timer_sync(timeout, [wdata = std::weak_ptr (this->m_data)] (const manapi::timer&) mutable
                    -> void {
                        auto data = wdata.lock();
                        assert ( !!data );

                        if ((data->status & (MANAPI__CTOKEN_FLAG_CANCEL|MANAPI__CTOKEN_FLAG_DISABLED))) {
                            return;
                        }

                        data->status |= MANAPI__CTOKEN_FLAG_CANCEL;

                        manapi__cancel_token_cancel(std::move(data));
                }).unwrap();

                if (this->m_data->timeout_struct)
                    this->m_data->timeout_struct.stop();

                this->m_data->timeout_struct = std::move(handler);
                this->m_data->status |= MANAPI__CTOKEN_FLAG_ASK_CANCEL;
            }
            catch (std::bad_alloc const &) {
                return status_resource_exhausted();
            }
            catch (std::exception const &e) {
                manapi_log_error(e.what());
                return status_unknown();
            }
        }
    }

    return status_ok();
}

manapi::cancel_token & manapi::cancel_token::tm(size_t timeout) {
    this->timeout(timeout).unwrap();
    return *this;
}

bool manapi::cancel_token::contains_cancel_callback() const {
    return this->m_data && (this->m_data->status & MANAPI__CTOKEN_FLAG_ASK_CANCEL);
}

void manapi::cancel_token::disable() {
    if (this->m_data) {
        this->m_data->status |= (MANAPI__CTOKEN_FLAG_DISABLED);

        if (this->m_data->timeout_struct) {
            this->m_data->timeout_struct.stop();
            this->m_data->timeout_struct = nullptr;
        }
    }
}

const std::shared_ptr<manapi::cancel_token_data_t> &manapi::cancel_token::data() const MANAPICORE_NOEXCEPT {
    return this->m_data;
}