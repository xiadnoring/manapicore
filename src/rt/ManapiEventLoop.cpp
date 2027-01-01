#include <csignal>
#include <memory>
#include <cstring>
#include <algorithm>

#include <manapicore/rt/ManapiEventLoop.hpp>
#include "../detail/ManapiEventLoopInternal.hpp"
#include <manapicore/ManapiUtils.hpp>
#include "../detail/ManapiUtils.hpp"
#include <manapicore/rt/ManapiTimer.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>

#include <manapicore/rt/ManapiSocket.hpp>
#include <manapicore/rt/ManapiThreadsMutex.hpp>
#include "../detail/ManapiUtils.hpp"
#include "../detail/ManapiEventStructuresInternal.hpp"
#include <manapicore/rt/ManapiRuntime.hpp>
#include "../detail/ManapiDefaultErrors.hpp"

#if MANAPICORE_CURL_DEPENDENCY
#   include <curl/curl.h>

#if MANAPICORE_CURL_DEPENDENCY
namespace manapi {
    static int curl_handle_socket (void *curl, socket_t fd, int revents, void *userp, void *) MANAPICORE_NOEXCEPT;
    static int curl_timeout_socket (void *, long timeout_ms, void *userp) MANAPICORE_NOEXCEPT;
    static socket_t curl_handle_open_socket (void *cbp, int socktype, void *addr);
    static int curl_handle_close_socket (void *cbp, curl_socket_t socket);
}
#endif
static_assert(manapi::ev::READ == CURL_POLL_IN && manapi::ev::WRITE == CURL_POLL_OUT, "need for review");
#endif

#ifdef _WIN32
#   define NOMINMAX
#   define WIN32_LEAN_AND_MEAN
#   include <windows.h>
#   include <processthreadsapi.h>
#endif

#define MANAPICORE_EV_TRY_CALLBACK try {
#define MANAPICORE_EV_CATCH_CALLBACK(s__) } catch (std::exception const &e) { manapi_log_error("ev:Callback '%s' failed due to %s", s__, e.what()); }

#define MANAPICORE_EV_UNWATCHER(classname, ctxname) void manapi::event_loop::event_loop::stop_watcher_ptr(ev::classname *w) MANAPICORE_NOEXCEPT { \
    if (w) { \
        w->unbind(+[](uv_handle_t *handle) -> void { std::unique_ptr<ev::internal::ctxname>  data (static_cast<ev::internal::ctxname *>(handle->data)); \
        handle->data = nullptr; if (data) { data->m_s.reset(); } }); \
    } }

#define MANAPICORE_EV_CANCEL(classname, ctxname) void manapi::event_loop::event_loop::stop_watcher_ptr(ev::classname *w) MANAPICORE_NOEXCEPT { \
    if (w && w->data()) { if (auto rhs = w->cancel()) { manapi_log_error ("%s failed due to %s", "cancel", ev::strerror (rhs)); } } \
    }

#define MANAPICORE_EV_UNWATCHER2(classname, ctxname) void manapi::event_loop::event_loop::stop_watcher_ptr(ev::classname *w) MANAPICORE_NOEXCEPT { \
    if (w) { \
        w->unbind(+[](uv_handle_t *handle) -> void { std::unique_ptr<ev::internal::ctxname> data (static_cast<ev::internal::ctxname *>(handle->data)); \
        handle->data = nullptr; if (data) { if (data->close_cb) { MANAPICORE_EV_TRY_CALLBACK data->close_cb(data->m_s); MANAPICORE_EV_CATCH_CALLBACK("close") } data->m_s.reset(); } }); \
    } }

enum event_loop_flags {
    EVENT_LOOP_FLAG_ACTIVE = 1<<0,
    EVENT_LOOP_FLAG_STOPPING = 1<<1,
    EVENT_LOOP_FLAG_WORKER_THREAD = 1<<2
};

namespace manapi::ev::internal {
#if MANAPICORE_CURL_DEPENDENCY
    struct curl_multi_deleter {
        void operator()(CURLM *curl_multi) MANAPICORE_NOEXCEPT {
            curl_multi_cleanup(curl_multi);
        }
    };
#endif

    struct async_ctx {
        std::shared_ptr<ev::async> m_s;
        ev::async_cb cb;
    };

    struct timer_ctx  {
        std::shared_ptr<ev::timer> m_s;
        ev::timer_cb cb;
    };

    struct prepare_ctx {
        std::shared_ptr<ev::prepare> m_s;
        ev::prepare_cb cb;
    };

    struct check_ctx {
        std::shared_ptr<ev::check> m_s;
        ev::check_cb cb;
    };

    struct idle_ctx {
        std::shared_ptr<ev::idle> m_s;
        ev::idle_cb cb;
    };

    struct io_ctx {
        std::shared_ptr<ev::io> m_s;
        ev::io_cb cb;
    };

    struct tcp_ctx {
        char type;
        std::shared_ptr<ev::tcp> m_s;
        close_cb_t<ev::tcp> close_cb;
    };

    struct tcp_accept_ctx : tcp_ctx {
        ev::tcp_accept_cb connection;
    };

    struct tcp_connection_ctx : tcp_ctx {
        ev::tcp_connection_cb read;
        ev::tcp_alloc_cb alloc_cb;
    };

    struct connect_base_ctx {
        char type;
    };

    struct connect_tcp_ctx : connect_base_ctx {
        std::shared_ptr<ev::connect> conn;
        ev::shared_tcp tcp;
        ev::connect_tcp_cb cb;
    };

    struct udp_ctx {
        close_cb_t<ev::udp> close_cb;
        std::shared_ptr<ev::udp> m_s;
        ev::udp_cb recv;
        ev::udp_alloc_cb alloc_cb;
    };

    struct udp_send_ctx {
        std::shared_ptr<ev::udp_send> m_s;
        ev::udp_send_cb send;
    };

    struct write_ctx {
        std::shared_ptr<ev::write> m_s;
        ev::write_cb write;
    };

    struct fs_ctx {
        std::shared_ptr<ev::fs> m_s;
        fs_cb cb;
        manapi::cancel_token token;
    };

    struct random_ctx {
        std::shared_ptr<ev::random> m_s;
        random_cb cb;
        manapi::cancel_token token;
    };

    struct getaddrinfo_ctx {
        std::shared_ptr<ev::getaddrinfo> m_s;
        getaddrinfo_cb cb;
        manapi::cancel_token token;
    };

    struct getnameinfo_ctx {
        std::shared_ptr<ev::getnameinfo> m_s;
        getnameinfo_cb cb;
        manapi::cancel_token token;
    };

    struct work_ctx {
        std::shared_ptr<ev::work> m_s;
        work_cb cb;
        after_work_cb after_cb;
    };

    struct adding_request_callback_data_t {
        std::move_only_function<void(manapi::event_loop *ev)> cb;
    };

#if MANAPICORE_CURL_DEPENDENCY
    struct curl_res_value_t {
        std::shared_ptr<CURL> self;
        std::move_only_function<void(CURLcode result)> finish;
        std::shared_ptr<ev::io> watcher;
    };
    struct curl_watcher_t {
        std::unique_ptr<CURLM, curl_multi_deleter> curl_multi{nullptr};
        std::unordered_map<CURL*, curl_res_value_t> curl_res{};
        manapi::timer timeout_watcher{nullptr};
        std::unordered_map<socket_t, std::shared_ptr<ev::io>> watchers;
    };
#endif

    struct request_callback_t {
        manapi::chain<adding_request_callback_data_t> callback_data{};
        std::mutex adding_mx;
        std::mutex adding_mcv;
        std::shared_ptr <ev::async> adding_async;
        std::move_only_function<void()> adding_async_cb{nullptr};
    };
}

struct fs_req_deleter {
    void operator()(uv_fs_t *req) {
        uv_fs_req_cleanup(req);
    }
};

struct addrinfo_deleter {
    void operator()(addrinfo *ai) {
        uv_freeaddrinfo(ai);
    }
};

std::unordered_map <size_t, std::shared_ptr<manapi::event_loop>> manapi::event_loop::m_events = {};
std::atomic<bool> manapi::event_loop::m_interrupted = false;
std::mutex manapi::event_loop::m_stop_mx;

static void handler_interrupt (int sig) {
    manapi::event_loop::interrupt(sig);
}

void manapi::ev::callback_watcher_async (uv_async_t *s) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::async_ctx *> (s->data)
        ->cb;
    if (cb) {
        MANAPICORE_EV_TRY_CALLBACK
        cb(static_cast<manapi::ev::internal::async_ctx *> (s->data)->m_s);
        MANAPICORE_EV_CATCH_CALLBACK("async")
    }
}

void manapi::ev::callback_watcher_timer (uv_timer_t *s) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::timer_ctx *> (s->data)
        ->cb;
    if (cb) {
        MANAPICORE_EV_TRY_CALLBACK
        cb (static_cast<manapi::ev::internal::timer_ctx *> (s->data)->m_s);
        MANAPICORE_EV_CATCH_CALLBACK("timer")
    }
}

void manapi::ev::callback_watcher_io (uv_poll_t *s, int status, int revents) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::io_ctx *> (s->data)
        ->cb;
    if (cb) {
        MANAPICORE_EV_TRY_CALLBACK
        cb(static_cast<manapi::ev::internal::io_ctx *> (s->data)->m_s, status, revents);
        MANAPICORE_EV_CATCH_CALLBACK("io")
    }
}

void manapi::ev::callback_watcher_idle (uv_idle_t *s) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::idle_ctx *> (s->data)
        ->cb;
    if (cb) {
        MANAPICORE_EV_TRY_CALLBACK
        cb(static_cast<manapi::ev::internal::idle_ctx *> (s->data)->m_s);
        MANAPICORE_EV_CATCH_CALLBACK("idle")
    }
}

void manapi::ev::callback_watcher_check (uv_check_t *s) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::check_ctx *> (s->data)
        ->cb;
    if (cb) {
        MANAPICORE_EV_TRY_CALLBACK
        /* NOTE: check callback is never invoked here (pre-existing behavior);
         * see bugs/eventloop-check-callback-not-invoked.md */
        (void) static_cast<manapi::ev::internal::check_ctx *> (s->data)->m_s;
        MANAPICORE_EV_CATCH_CALLBACK("check")
    }
}

void manapi::ev::callback_watcher_prepare (uv_prepare_t *s) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::prepare_ctx *> (s->data)
        ->cb;
    if (cb) {
        MANAPICORE_EV_TRY_CALLBACK
        cb (static_cast<manapi::ev::internal::prepare_ctx *> (s->data)->m_s);
        MANAPICORE_EV_CATCH_CALLBACK("prepare")
    }
}

void manapi::ev::callback_watcher_tcp_accept (uv_tcp_t *s, int status) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::tcp_accept_ctx *> (s->data)
        ->connection;
    assert(cb && "ev:User callback wasn't set");
    MANAPICORE_EV_TRY_CALLBACK
    cb (static_cast<manapi::ev::internal::tcp_accept_ctx *> (s->data)->m_s, status);
    MANAPICORE_EV_CATCH_CALLBACK("tcp accept")
}

void manapi::ev::callback_watcher_tcp_read (uv_stream_t *s, ssize_t nread, const uv_buf_t *buf) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::tcp_connection_ctx *> (s->data)
        ->read;
    assert(cb && "ev:User callback wasn't set");
    MANAPICORE_EV_TRY_CALLBACK
    cb(static_cast<manapi::ev::internal::tcp_connection_ctx *> (s->data)->m_s, nread, buf);
    MANAPICORE_EV_CATCH_CALLBACK("tcp read")
}

void manapi::ev::callback_watcher_udp_recv (uv_udp_t *s, ssize_t nread, const uv_buf_t *buf, const sockaddr *addr, unsigned m_flags) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    auto &cb = static_cast<manapi::ev::internal::udp_ctx *> (s->data)
        ->recv;
    assert(cb && "ev:User callback wasn't set");
    MANAPICORE_EV_TRY_CALLBACK
    cb(static_cast<manapi::ev::internal::udp_ctx *> (s->data)->m_s, nread, buf, addr, m_flags);
    MANAPICORE_EV_CATCH_CALLBACK("udp recv")
}

void manapi::ev::callback_watcher_udp_send (uv_udp_send_t *s, int status) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    std::unique_ptr<manapi::ev::internal::udp_send_ctx> ss (static_cast<manapi::ev::internal::udp_send_ctx *> (s->data));
    s->data = nullptr;
    auto &cb =ss->send;
    assert(cb && "ev:User callback wasn't set");
    MANAPICORE_EV_TRY_CALLBACK
    cb (ss->m_s, status);
    MANAPICORE_EV_CATCH_CALLBACK("udp send")
}

void manapi::ev::callback_watcher_write (uv_write_t *s, int status) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    std::unique_ptr<manapi::ev::internal::write_ctx> ss (static_cast<manapi::ev::internal::write_ctx *> (s->data));
    s->data = nullptr;
    auto &cb = ss->write;
    assert(cb && "ev:User callback wasn't set");
    MANAPICORE_EV_TRY_CALLBACK
    cb (ss->m_s, status);
    MANAPICORE_EV_CATCH_CALLBACK("write")
}

void manapi::ev::callback_watcher_connect_tcp(uv_connect_t *s, int status) MANAPICORE_NOEXCEPT {
    if (s->data) {
        /* otherwise it was cancelled */
        std::unique_ptr<manapi::ev::internal::connect_tcp_ctx> ss (static_cast<manapi::ev::internal::connect_tcp_ctx *> (s->data));
        s->data = nullptr;
        MANAPICORE_EV_TRY_CALLBACK
        if (ss->cb)
            ss->cb(ss->tcp, status);
        MANAPICORE_EV_CATCH_CALLBACK("connect")
    }
}


void manapi::ev::callback_watcher_fs(uv_fs_t *req) MANAPICORE_NOEXCEPT {
    assert(req->data && "ev:User data wasn't set");

    if (req->data) {
        /* otherwise it was cancelled */
        bool finish = true;


        MANAPICORE_EV_TRY_CALLBACK
        auto ss = static_cast<manapi::ev::internal::fs_ctx *> (req->data);
        if (ss->cb) {
            finish = ss->cb(ss->m_s);
        }
        MANAPICORE_EV_CATCH_CALLBACK("fs")

        if (finish) {
            std::unique_ptr<manapi::ev::internal::fs_ctx> ss1 (static_cast<manapi::ev::internal::fs_ctx *> (req->data));
            std::unique_ptr<uv_fs_t, fs_req_deleter> req_own (req);
            req->data = nullptr;

            ss1->token.disable();
        }

    }
    else {
        std::unique_ptr<uv_fs_t, fs_req_deleter> req_own (req);
    }
}

void manapi::ev::callback_watcher_random(uv_random_t *s, int status, void *buff, std::size_t size) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
    if (s->data) {
        /* otherwise it was cancelled */
        std::unique_ptr<manapi::ev::internal::random_ctx> ss (static_cast<manapi::ev::internal::random_ctx *> (s->data));
        s->data = nullptr;
        MANAPICORE_EV_TRY_CALLBACK
        if (ss->cb)
            ss->cb(ss->m_s, status, buff, size);
        MANAPICORE_EV_CATCH_CALLBACK("random")
        ss->token.disable();
    }
}

void manapi::ev::callback_watcher_getnameinfo(uv_getnameinfo_t *req, int status, const char *hostname, const char *service) MANAPICORE_NOEXCEPT {
    assert(req->data && "ev:User data wasn't set");
    if (req->data) {
        /* otherwise it was cancelled */
        std::unique_ptr<manapi::ev::internal::getnameinfo_ctx> s (static_cast<manapi::ev::internal::getnameinfo_ctx *> (req->data));
        req->data = nullptr;
        MANAPICORE_EV_TRY_CALLBACK
        if (s->cb)
            s->cb(s->m_s, status, hostname, service);
        MANAPICORE_EV_CATCH_CALLBACK("getnameinfo")
        s->token.disable();
    }
}

void manapi::ev::callback_watcher_getaddrinfo(uv_getaddrinfo_t *req, int status, addrinfo *res) MANAPICORE_NOEXCEPT {
    assert(req->data && "ev:User data wasn't set");
    std::unique_ptr<addrinfo, addrinfo_deleter> res_own (res);

    if (req->data) {
        /* otherwise it was cancelled */
        std::unique_ptr<manapi::ev::internal::getaddrinfo_ctx> s (static_cast<manapi::ev::internal::getaddrinfo_ctx *> (req->data));
        req->data = nullptr;
        MANAPICORE_EV_TRY_CALLBACK
        if (s->cb)
            s->cb(s->m_s, status, res_own.release());
        MANAPICORE_EV_CATCH_CALLBACK("getaddrinfo")
        s->token.disable();
    }
}

void manapi::ev::callback_watcher_after_work(uv_work_t *req, int status) MANAPICORE_NOEXCEPT {
    assert(req->data && "ev:User data wasn't set");

    if (req->data) {
        /* otherwise it was cancelled */
        std::unique_ptr<manapi::ev::internal::work_ctx> s (static_cast<manapi::ev::internal::work_ctx *> (req->data));
        req->data = nullptr;
        MANAPICORE_EV_TRY_CALLBACK
        if (s->after_cb)
            s->after_cb(s->m_s, status);
        MANAPICORE_EV_CATCH_CALLBACK("after work")
    }
}

void manapi::ev::callback_watcher_work(uv_work_t *req) MANAPICORE_NOEXCEPT {
    assert(req->data && "ev:User data wasn't set");

    if (req->data) {
        auto s = static_cast<manapi::ev::internal::work_ctx *> (req->data);
        /* otherwise it was cancelled */
        MANAPICORE_EV_TRY_CALLBACK
        if (s->cb)
            s->cb(s->m_s);
        MANAPICORE_EV_CATCH_CALLBACK("work")
    }
}


void manapi::ev::callback_watcher_tcp_connection_alloc(uv_handle_t *handle, size_t suggested_size, uv_buf_t *buf) MANAPICORE_NOEXCEPT {
    assert(handle->data && "ev:User data wasn't set");
    auto s = static_cast<manapi::ev::internal::tcp_connection_ctx *> (handle->data);
    assert((s->alloc_cb && "ev:User cb wasn't set"));
    MANAPICORE_EV_TRY_CALLBACK
    s->alloc_cb(s->m_s, suggested_size, buf);
    MANAPICORE_EV_CATCH_CALLBACK("tcp conn alloc")
}

void manapi::ev::callback_watcher_udp_alloc(uv_handle_t *handle, size_t suggested_size, uv_buf_t *buf) MANAPICORE_NOEXCEPT {
    assert(handle->data && "ev:User data wasn't set");
    auto s = static_cast<manapi::ev::internal::udp_ctx *> (handle->data);
    assert((s->alloc_cb && "ev:User cb wasn't set"));
    MANAPICORE_EV_TRY_CALLBACK
    s->alloc_cb(s->m_s, suggested_size, buf);
    MANAPICORE_EV_CATCH_CALLBACK("tcp udp alloc")
}

void manapi::ev::callback_close_cb(uv_handle_t *s) MANAPICORE_NOEXCEPT {
    assert(s->data && "ev:User data wasn't set");
}

static void manapi__event_loop_try_tasks(std::shared_ptr<manapi::event_task_pool> &tp,
    const manapi::ev::shared_prepare &prepare_tasks,
    const manapi::ev::shared_idle &idle_tasks) {
    if (!tp->try_task()) {
        tp->set_notify();

        prepare_tasks->stop();
        idle_tasks->stop();
    }
}

static void manapi__event_loop_free_on_finish_cb( std::map <size_t, std::move_only_function<void()>> &m ) {
    while (!m.empty()) {
        const auto it = m.begin();
        if (it->second) {
            try {
                it->second();
            }
            catch (std::exception const &e) {
                manapi_log_error("eventloop:finish callback failed due to %s", e.what());
            }
        }
        m.erase(it);
    }
}

static void manapi__event_loop_call_on_finish_cb( std::unordered_map<std::size_t, int> &ids, std::map<std::pair<int, std::size_t>, manapi::reference<manapi::event_loop_finish_cb_data_t>> &data) {
    while (!data.empty()) {
        auto p = data.extract( data.begin() );
        if (p.empty()) continue;

        ids.erase( p.key().second );

        auto &pd = p.mapped();
        if (pd->cb) {
            pd->cb ( std::move(pd->token) );
        }
        else {
            pd->token.clear();
            pd->token.reset();

            continue;
        }

        break;
    }
}

static manapi::ev::status manapi__event_loop_register(std::mutex &stop_mx, std::unordered_map <size_t, std::shared_ptr<manapi::event_loop>> &events, std::shared_ptr<manapi::event_loop> loop) MANAPICORE_NOEXCEPT {
    std::lock_guard<std::mutex> lk (stop_mx);

    try {
        events.insert({reinterpret_cast<std::size_t> (loop.get()),
            loop});
        return manapi::ev::status_ok();
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

static void manapi__event_loop_unregister(std::mutex &stop_mx, std::unordered_map <size_t, std::shared_ptr<manapi::event_loop>> &events, manapi::event_loop *loop) MANAPICORE_NOEXCEPT {
    std::lock_guard<std::mutex> lk (stop_mx);
    events.erase(reinterpret_cast<std::size_t> (loop));
}

#if MANAPICORE_CURL_DEPENDENCY
[[maybe_unused]] static void manapi__handle_curl_exec_connections(manapi::ev::internal::curl_watcher_t *w) {
    int running_handles = 0;
    auto mcode = curl_multi_perform(w->curl_multi.get(), &running_handles);

    if (mcode != CURLM_OK) {
        return;
    }
}

static void manapi__handle_curl_check_connections(manapi::ev::internal::curl_watcher_t *w) {

    int msgs_left;
    CURLMsg *msg;
    while (true) {
        msg = curl_multi_info_read(w->curl_multi.get(), &msgs_left);

        if (!msg) {
            break;
        }

        if (msg->msg == CURLMSG_DONE) {
            curl_multi_remove_handle(w->curl_multi.get(), msg->easy_handle);
            auto data = w->curl_res.extract(msg->easy_handle);
            if(data.empty()) {
                continue;
            }
            if (data.mapped().watcher) {
                manapi::rt::eventloop()->stop_watcher(data.mapped().watcher);
            }
            data.mapped().finish(msg->data.result);
        }
    }
}
#endif

manapi::event_loop::event_loop() {
    this->m_data = std::make_unique<event_loop_data_t>();
    this->m_data->self = this;
}

manapi::ev::status_or<std::shared_ptr<manapi::event_loop>> manapi::event_loop::create(int flags, std::shared_ptr<worker_pool> taskpool, std::shared_ptr<timer_pool> tmpool, std::shared_ptr<manapi::logger> logger) {
    std::shared_ptr<manapi::event_loop> ev;
    ev::status status;

    if (!taskpool || !tmpool) {
        return ev::status_invalid_argument("event_loop:create: null taskpool or timer_pool");
    }

    try {
        ev = std::shared_ptr<manapi::event_loop>(new manapi::event_loop());
        ev->m_data->m_loop = std::make_unique<uv_loop_t>();

        /* initialize the loop immediately: any later OOM must leave a valid
         * initialized loop behind so that the destructor can drain it */
        if (auto rhs = uv_loop_init(ev->m_data->m_loop.get())) {
            status = ev::status_internal("uv_loop_init:Failed", rhs);
            /* the loop was never initialized: drop it so that the destructor
             * does not try to walk/close an uninitialized uv_loop_t */
            ev->m_data->m_loop.reset();
            goto err;
        }

#if MANAPICORE_CURL_DEPENDENCY
        ev->m_data->m_curl_watcher = std::make_unique<ev::internal::curl_watcher_t>();
#endif

        ev->m_data->m_callback_watcher = std::make_unique<ev::internal::request_callback_t>();
        ev->m_data->m_logger = std::move(logger);
        ev->m_data->m_taskpool = std::move(taskpool);
        ev->m_data->m_flags = 0;

        if (flags & event_loop::FLAG_WORKER_THREAD) {
            ev->m_data->m_flags |= EVENT_LOOP_FLAG_WORKER_THREAD;

            ev->m_data->m_idle_worker_tasks = ev->create_watcher_idle([ev = ev.get()] (const ev::shared_idle &) mutable
                                                                      -> void {
                ev->m_data->m_taskpool->task();
            }).unwrap();
        }

        ev->m_data->m_idle_tasks = ev->create_watcher_idle([ev = ev.get()] (const ev::shared_idle &) mutable
            -> void {
            ::manapi__event_loop_try_tasks(ev->m_data->m_task_pool,
                                           ev->m_data->m_prepare_tasks,
                                           ev->m_data->m_idle_tasks);
        }).unwrap();

        ev->m_data->m_prepare_tasks = ev->create_watcher_prepare([ev = ev.get()] (const ev::shared_prepare &) mutable
            -> void {

            ::manapi__event_loop_try_tasks(ev->m_data->m_task_pool,
                                           ev->m_data->m_prepare_tasks,
                                           ev->m_data->m_idle_tasks);

        }).unwrap();

        ev->m_data->m_task_pool = std::make_shared<manapi::event_task_pool>();
        ev->m_data->m_task_pool->set_notify_cb([ev = ev.get()] () -> void {
            ev->m_data->m_idle_tasks->start();
            ev->m_data->m_prepare_tasks->start();
        });
        ev->m_data->m_task_pool->set_notify();

        ev->m_data->m_callback_watcher->adding_async = ev->create_watcher_async([ev = ev.get()] (const std::shared_ptr<ev::async> &w)
            -> void { ev->custom_watcher_callback_async(w); }).unwrap();

        ev->m_data->m_callback_watcher->adding_async->unref();
        ev->m_data->m_callback_watcher->adding_async_cb = [ev = ev.get()] ()
            -> void { ev->m_data->m_callback_watcher->adding_async->send(); };

#if MANAPICORE_CURL_DEPENDENCY


        ev->m_data->m_curl_watcher->curl_multi.reset(curl_multi_init());

        if (!ev->m_data->m_curl_watcher->curl_multi) {
            manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "curl_multi_init");
            status = ev::status_internal("curl_multi_init", ev::ERR_NOMEM);
            goto err;
        }

        curl_multi_setopt(ev->m_data->m_curl_watcher->curl_multi.get(), CURLMOPT_SOCKETFUNCTION, manapi::curl_handle_socket);
        curl_multi_setopt(ev->m_data->m_curl_watcher->curl_multi.get(), CURLMOPT_SOCKETDATA, ev->m_data.get());

        curl_multi_setopt(ev->m_data->m_curl_watcher->curl_multi.get(), CURLMOPT_TIMERFUNCTION, manapi::curl_timeout_socket);
        curl_multi_setopt(ev->m_data->m_curl_watcher->curl_multi.get(), CURLMOPT_TIMERDATA, ev->m_data.get());

        ev->m_data->m_curl_watcher->timeout_watcher = tmpool->append_timer_sync(0, [ev = ev.get()](manapi::timer) {
            int running_handles = 0;
            curl_multi_socket_action(ev->m_data->m_curl_watcher->curl_multi.get(), CURL_SOCKET_TIMEOUT, 0, &running_handles);
            ::manapi__handle_curl_check_connections(ev->m_data->m_curl_watcher.get());
        }).unwrap();

#endif

        int rhs;

        if ((rhs = ev->m_data->m_prepare_tasks->start())) {
            status = ev::status_unknown("prepare_tasks::start", rhs);
            goto err;
        }

        if ((rhs = ev->m_data->m_idle_tasks->start()) || (ev->m_data->m_idle_worker_tasks && (rhs = ev->m_data->m_idle_worker_tasks->start()))) {
            status = ev::status_unknown("idle_tasks::start", rhs);
            goto err;
        }

        /* interrupted */
        ev->m_data->m_interrupted_watcher = ev->create_watcher_async([ev = ev.get()] (const std::shared_ptr<ev::async> &)
            -> void { ev->send_stop( manapi::stop_token () ); }).unwrap();

        /* NOTE: the raw pointer is captured on purpose — a shared_ptr capture
         * would create a cycle event_loop -> m_stopping -> fin_cb -> event_loop
         * and the loop would never be destroyed. The token is owned by m_data,
         * so the callback can only run while the loop is alive; the destructor
         * clears the callback to keep late unrefs safe */
        ev->m_data->m_stopping = manapi::stop_token ([ev = ev.get()] () -> void {
            ::manapi__event_loop_free_on_finish_cb(ev->m_data->m_clean_up_cbs);
            assert(ev->m_data->m_finish_cbs.empty());
            ev->m_data->m_finish_cbs.clear();
            ev->m_data->m_clean_up_cbs.clear();
            ev->m_data->m_stopping_last = nullptr;

            if (ev->m_data->m_flags & EVENT_LOOP_FLAG_ACTIVE) {
                ::uv_stop(ev->m_data->m_loop.get());
            }

            manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "eventloop:stop() has been finished");
        }, STOP_TOKEN_FLAG_IMMEDIATELY_CALL);

        ev->m_data->m_stopping_last = &ev->m_data->m_stopping;

        return ev;
    }
    catch (std::bad_alloc const &) {
        manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "%s", "event_loop:create failed due to out of memory");
        status = ev::status_resource_exhausted("event_loop:create failed due to out of memory");
        goto err;
    }
    catch (manapi::exception const &e) {
        /* unwrap() on a failed watcher creation: preserve the real error code */
        manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "%s due to %s", "event_loop:create failed", e.what());
        status = ev::status(static_cast<manapi::errc>(e.errc()), e.what(), 0);
        goto err;
    }
    catch (std::exception const &e) {
        manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "%s due to %s", "event_loop:create failed", e.what());
        status = ev::status_unknown("event_loop:create failed");
    }

err:
    if (ev) {
        ev->m_data->m_stopping.clear();
        ev->m_data->m_stopping.reset();
        ev->m_data->m_stopping_last = nullptr;
    }

    return status;
}

manapi::event_loop::~event_loop() {
    ::manapi__event_loop_unregister (event_loop::m_stop_mx, event_loop::m_events, this);

    if (!this->m_data) {
        /* partially constructed (e.g. OOM in create()) — nothing to release */
        return;
    }

    /* break the stop_token chain and disable the stop callback: any late
     * unref of a copied token must not touch the dying loop */
    this->m_data->m_stopping_last = nullptr;
    this->m_data->m_stopping.clear();
    this->m_data->m_stopping.reset();

    if (this->m_data->m_callback_watcher) {
        std::lock_guard<std::mutex> lk (this->m_data->m_callback_watcher->adding_mx);
        this->stop_watcher(std::move(this->m_data->m_callback_watcher->adding_async));
        this->m_data->m_callback_watcher->adding_async_cb = nullptr;
    }

    for (auto &p : this->m_data->m_finish_cbs) {
        p.second->token.clear();
    }

    this->stop_watcher(std::move(this->m_data->m_interrupted_watcher));
    this->stop_watcher(std::move(this->m_data->m_prepare_tasks));
    this->stop_watcher(std::move(this->m_data->m_idle_tasks));
    this->stop_watcher(std::move(this->m_data->m_idle_worker_tasks));

    // !!! MUST BE HERE !!!
    // CALLS A CALLBACK ON DESTROY
#if MANAPICORE_CURL_DEPENDENCY
    if (this->m_data->m_curl_watcher) {
        this->m_data->m_curl_watcher->curl_multi.reset ();
    }
#endif

    /* the loop must be fully drained: every watcher has to be closed and
     * its close callback executed, otherwise libuv internals and watcher
     * contexts leak (close callbacks are only executed by uv_run) */
    if (this->m_data->m_loop) {
        auto *loop = this->m_data->m_loop.get();

        ::uv_walk(loop, [] (uv_handle_t *handle, void *) -> void {
            if (!::uv_is_closing(handle)) {
                ::uv_close(handle, nullptr);
            }
        }, nullptr);

        /* flush the close callbacks: closing handles may no longer count as
         * "alive", so run the loop at least once unconditionally */
        do {
            if (!::uv_run(loop, UV_RUN_ONCE)) {
                break;
            }
        } while (::uv_loop_alive(loop));

        ::uv_loop_close(loop);
    }

    manapi_log_trace2("manapicore", "evloop:delete event_loop %p", this);
}

void manapi::event_loop::setup_handle_interrupt() MANAPICORE_NOEXCEPT {
#ifdef _WIN32
    signal (SIGBREAK, handler_interrupt);
#else
    signal (SIGPIPE, SIG_IGN);
    signal (SIGKILL, handler_interrupt);
    signal (SIGSTOP, handler_interrupt);
#endif
    signal (SIGINT, handler_interrupt);
    signal (SIGSEGV, handler_interrupt);
    signal (SIGFPE, handler_interrupt);
    signal (SIGILL, handler_interrupt);
    signal (SIGABRT, handler_interrupt);
    signal (SIGTERM, handler_interrupt);
}

void manapi::event_loop::send_stop( manapi::stop_token token ) MANAPICORE_NOEXCEPT {
    if (!(this->m_data->m_flags & EVENT_LOOP_FLAG_ACTIVE)) {
        return;
    }

    if (!this->m_data->m_stopping_last) {
        return;
    }

    this->m_data->m_stopping_last = this->m_data->m_stopping_last->next( std::move(token) );

    if (this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING) {
        return;
    }

    this->m_data->m_flags |= EVENT_LOOP_FLAG_STOPPING;

    this->m_data->m_stopping.reset();
    manapi__event_loop_call_on_finish_cb ( this->m_data->m_finish_ids_cbs, this->m_data->m_finish_cbs );
}

void manapi::event_loop::wait_all (bool shutdown) MANAPICORE_NOEXCEPT {
    if (!(this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING)) {
        this->send_stop( manapi::stop_token () );
    }

    ::manapi__event_loop_unregister (event_loop::m_stop_mx, event_loop::m_events, this);

    /* break the m_stopping self-reference cycle even when the loop never ran:
     * the stop callback captures the event loop shared_ptr, so without this
     * the loop would never be destroyed */
    this->m_data->m_stopping_last = nullptr;
    this->m_data->m_stopping.reset();

    this->stop_watcher(std::move(this->m_data->m_interrupted_watcher));
    this->stop_watcher(std::move(this->m_data->m_idle_worker_tasks));
//    this->stop_watcher(std::move(this->m_data->m_idle_tasks));
//    this->stop_watcher(std::move(this->m_data->m_prepare_tasks));


    if (this->m_data->m_loop) {
        auto ctx = manapi::rt::current();
        bool is_last_iter = false;

        this->m_data->m_idle_tasks->unref();
        this->m_data->m_prepare_tasks->unref();

        while (true) {
//            task_pool->set_notify_cb([task_pool, this] () -> void {
//                auto idle_tasks_res = this->create_watcher_idle(
//                    [task_pool, this] (const ev::shared_idle &w) -> void {
//                    while (true) {
//                        if (!task_pool->try_task()) {
//                            break;
//                        }
//                    }
//                    task_pool->set_notify();
//
//                    auto const m_loop = this->loop();
//                    this->stop_watcher(w);
//
//                    // try again (idle_tasks can be the last one)
//                    manapi::rt::current()->timer_pool()->stop();
//
//                    if (!::uv_loop_alive(m_loop)) {
//                        ::uv_stop(m_loop);
//                    }
//                });
//
//                if (!idle_tasks_res) {
//                    if (!this->m_data->m_loop) {
//                        manapi_log_warn("New tasks were added when event loop is deactivated");
//                        manapi::print_stacktrace();
//                        return;
//                    }
//
//                    idle_tasks_res.err().log();
//                    throw std::bad_alloc{};
//                }
//
//                auto idle_tasks = idle_tasks_res.unwrap();
//                if (auto rhs = idle_tasks->start()) {
//                    manapi_log_error("%s:%s failed due to %s", "event loop", "idle taskpool start",
//                        ev::strerror(rhs));
//                }
//            });

            this->m_data->m_flags |= EVENT_LOOP_FLAG_ACTIVE;
            while (this->m_data->m_task_pool->try_task()) {}
//
//            this->m_data->m_task_pool->set_notify();

            // it's useful if TimeEvent is removed in TimerPool
            ctx->timer_pool()->run_once();
            ctx->timer_pool()->stop();

            auto const rhs = ::uv_run(this->loop(), UV_RUN_DEFAULT);
            if (this->m_data->m_flags & EVENT_LOOP_FLAG_ACTIVE) {
                this->m_data->m_flags ^= EVENT_LOOP_FLAG_ACTIVE;
            }

            if (!rhs && !::uv_loop_alive(this->loop()) && !this->m_data->m_task_pool->tasks_size()) {

                std::lock_guard<std::mutex> lk (this->m_data->m_callback_watcher->adding_mx);

                manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "uv_loop_alive has returned 0 shutdown = %d deps=%zu",
                                    static_cast<int>(shutdown), this->m_data->m_deps);

                if (is_last_iter) {
                    break;
                }

                if (shutdown) {
                    if (!this->m_data->m_deps) {

                        this->m_data->m_callback_watcher->adding_async->ref();
                        this->m_data->m_idle_tasks->ref();

                        this->stop_watcher(std::move(this->m_data->m_callback_watcher->adding_async));
                        this->stop_watcher(std::move(this->m_data->m_prepare_tasks));
                        this->stop_watcher(std::move(this->m_data->m_idle_tasks));

                        this->m_data->m_task_pool->set_notify_cb(nullptr);

                        ctx->timer_pool()->clear();

                        is_last_iter = true;
                    }
                }
                else {
                    break;
                }
            }
        }

        if (shutdown) {
            manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "eventloop:well done");
#if MANAPICORE_CURL_DEPENDENCY
            if (this->m_data->m_curl_watcher->timeout_watcher)
                this->m_data->m_curl_watcher->timeout_watcher.stop();
#endif
            if (auto rhs = ::uv_loop_close(this->m_data->m_loop.get())) {
#ifndef MANAPICORE_DISABLE_TRACE_HARD
                ::uv_print_all_handles(this->loop(), stderr);
#endif
                manapi_log_error("%s failed due to %s", "uv_loop_close", ev::strerror(rhs));
            }
            else {
                this->m_data->m_loop.reset();
            }

            if (this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING) {
                this->m_data->m_flags ^= EVENT_LOOP_FLAG_STOPPING;
            }

            if (this->m_data->m_flags & EVENT_LOOP_FLAG_ACTIVE) {
                this->m_data->m_flags ^= EVENT_LOOP_FLAG_ACTIVE;
            }
        }
    }
}

manapi::future<> manapi::event_loop::stop () {
    using promise = manapi::rt::promise_sync<void>;
    co_await promise ( [this] (promise::resolve_t resolve) -> void {
        manapi::stop_token token ([resolve = std::move(resolve)] ()
                                      -> void { resolve (); });
        this->send_stop( token );
    } );
}

size_t manapi::event_loop::subscribe_finish(int priority, std::move_only_function<void(manapi::stop_token)> cb) {

    if (this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING) {
        throw std::runtime_error ("event loop is stopping");
    }

    auto id = this->m_data->m_callback_last_id++;

    auto fin_id = std::make_pair( priority, id );
    auto data = manapi::reference<event_loop_finish_cb_data_t> (new event_loop_finish_cb_data_t());

    data->cb = std::move(cb);

    try {
        data->token = manapi::stop_token ([data, p = this->m_data->m_stopping] () -> void {
            auto &ev = manapi::rt::eventloop();
            manapi__event_loop_call_on_finish_cb ( ev->m_data->m_finish_ids_cbs, ev->m_data->m_finish_cbs );
        });

        this->m_data->m_finish_ids_cbs.insert({id, priority});
        this->m_data->m_finish_cbs.insert({fin_id, data});
    }
    catch (...) {
        data->token.clear();
        data->token.reset();

        this->m_data->m_finish_ids_cbs.erase(id);

        std::rethrow_exception(std::current_exception());
    }
    return id;
}

std::size_t manapi::event_loop::subscribe_clean_up(std::move_only_function<void()> cb) {
    if (this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING) {
        throw std::runtime_error ("event loop is stopping");
    }

    auto id = this->m_data->m_callback_last_id++;

    if (!this->m_data->m_clean_up_cbs.insert({id, std::move(cb)}).second) {
        throw manapi::exception (ERR_INTERNAL, "evloop::subscribe_clean_up:index %zu exists", id);
    }

    return id;

}

void manapi::event_loop::unsubscribe_clean_up(std::size_t id) {
    if (!id) { return; }
    this->m_data->m_clean_up_cbs.erase(id);

}

void manapi::event_loop::unsubscribe_finish(std::size_t id) {
    if (!id) { return; }
    auto it = this->m_data->m_finish_ids_cbs.find(id);
    if (it == this->m_data->m_finish_ids_cbs.end()) return;
    auto zit = this->m_data->m_finish_cbs.find({ it->second, it->first });
    if (zit != this->m_data->m_finish_cbs.end()) {
        zit->second->token.clear();
    }
    this->m_data->m_finish_ids_cbs.erase( it );
}

manapi::ev::loop_ref manapi::event_loop::loop() const MANAPICORE_NOEXCEPT {
    return this->m_data->m_loop.get();
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::tcp>> manapi::event_loop::create_watcher_tcp_accept( ev::tcp_accept_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::tcp>();
        auto ctx = new ev::internal::tcp_accept_ctx;

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");

        if (auto rhs = w->bind(loop))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);

        ctx->type = 1;
        ctx->m_s = w;
        ctx->connection = std::move(callback);
        ctx->close_cb = nullptr;

        w->data(ctx);

        return w;
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::tcp>> manapi::event_loop::create_watcher_tcp_connection( ev::tcp_connection_cb read, ev::tcp_alloc_cb alloc_cb) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::tcp>();
        auto ctx = std::make_unique<ev::internal::tcp_connection_ctx>();
        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        ctx->type = 0;
        ctx->m_s = w;
        ctx->read = std::move(read);
        ctx->alloc_cb = std::move(alloc_cb);
        ctx->close_cb = nullptr;

        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::pair<std::shared_ptr<manapi::ev::connect>, std::shared_ptr<manapi::ev::tcp>>> manapi::event_loop::connect_tcp(const sockaddr *addr, ev::connect_tcp_cb on_connect, ev::tcp_connection_cb read, ev::tcp_alloc_cb alloc_cb) MANAPICORE_NOEXCEPT {
    try {
        auto c = std::make_shared<ev::connect>();

        auto ctx = std::make_unique<ev::internal::connect_tcp_ctx>();

        auto status = this->create_watcher_tcp_connection(std::move(read), std::move(alloc_cb));
        if (!status)
            return status.err();
        auto w = status.unwrap();

        if (auto rhs = c->bind(w->custom(), addr, ev::callback_watcher_connect_tcp)) {
            this->stop_watcher(std::move(w));
            return manapi::ev::status_invalid_argument("ev:Bind(tcp) failed", rhs);
        }

        ctx->cb = std::move(on_connect);
        ctx->tcp = w;
        ctx->conn = c;

        c->data(ctx.release());

        return std::make_pair(std::move(c), std::move(w));
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::udp>> manapi::event_loop::create_watcher_udp(ev::udp_cb recv, ev::udp_alloc_cb alloc_cb) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::udp>();
        auto ctx = std::make_unique<ev::internal::udp_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop)) {
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        }
        ctx->m_s = w;
        ctx->recv = std::move(recv);
        ctx->alloc_cb = std::move(alloc_cb);

        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

manapi::status manapi::event_loop::request_callback(std::move_only_function<void(event_loop *ev)> cb) MANAPICORE_NOEXCEPT {
    return this->request_callback(&cb);
}

manapi::status manapi::event_loop::request_callback(std::move_only_function<void(event_loop *ev)> *cb) MANAPICORE_NOEXCEPT {
    try {
        std::unique_lock<std::mutex> lk (this->m_data->m_callback_watcher->adding_mx);
        if (!this->m_data->m_callback_watcher->adding_async) {
            return status_internal("request_callback:eventloop was stopped");
        }
        this->m_data->m_callback_watcher->callback_data.push_back({nullptr});
        this->m_data->m_callback_watcher->callback_data.back().cb = std::move(*cb);
        this->m_data->m_deps++;
        lk.unlock();
        this->m_data->m_callback_watcher->adding_mcv.unlock();
        this->m_data->m_callback_watcher->adding_async_cb();
        return status_ok();
    }
    catch (std::exception const &e) {
        manapi_log_error("%s due to %s", "request_callback:Failed",e.what());
        return status_internal("request_callback:Failed");
    }
}

void manapi::event_loop::custom_watcher_callback_async(const std::shared_ptr<ev::async> &) {
    if (this->m_data->m_callback_watcher->adding_mx.try_lock()) {
        auto list = std::move(this->m_data->m_callback_watcher->callback_data);
        this->m_data->m_callback_watcher->adding_mx.unlock();

        while (!list.empty()) {
            auto data = std::move(list.front());
            list.pop_front();

            this->decrease_deps();

            try {
                data.cb(this);
            }
            catch (std::exception const &e) {
                manapi_log_error("custom cb:Failed callback due to %s", e.what());
            }
        }
    }
}

#if MANAPICORE_CURL_DEPENDENCY
namespace manapi {

static manapi::ev::status_or<std::shared_ptr<manapi::ev::io>> curl_handle_watcher_gen (manapi::event_loop_data_t * data, manapi::socket_t fd) MANAPICORE_NOEXCEPT {
    try {
        return data->self->create_watcher_socket(fd, [data, fd] (const std::shared_ptr<ev::io> &, int, int revents)
                -> void {
            auto data2 = data;
            int cnt; auto rhs = curl_multi_socket_action(data->m_curl_watcher->curl_multi.get(), fd, (revents & 0b11), &cnt);
            if (rhs != CURLM_OK) {
                data->m_logger->debug("curl_multi_socket_action(...) returned an invalid response: {}", static_cast<int>(rhs));
            }
            ::manapi__handle_curl_check_connections(data2->m_curl_watcher.get());
        });
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

static manapi::socket_t curl_handle_open_socket (void *, int, void *addr) {
    manapi::socket_t fd;

    try {
        auto curladdr = static_cast<curl_sockaddr*>(addr);
        auto res = manapi::rt::create_socket(curladdr->family, curladdr->protocol, curladdr->socktype);
        if (!res) {
            manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "curl open sock failed: %.*s",
                res.message().size(), res.message().data());
            return -1;
        }
        fd = res.unwrap();
    }
    catch (std::exception const &e) {
        manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "curl open sock failed: %s", e.what());
        return -1;
    }

    manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "curl open sock: %d", fd);

    return fd;
}

static int curl_handle_socket (void *curl, manapi::socket_t fd, int revents, void *userp, void *) MANAPICORE_NOEXCEPT {
    try {
        auto data = static_cast<event_loop_data_t *> (userp);

        if (!data)
            return -1;

        if ((revents & 0b11)) {
            auto it = data->m_curl_watcher->watchers.find(fd);

            if (it != data->m_curl_watcher->watchers.end()) {
                it->second->restart(revents);
            }
            else {
                auto watcher_res = curl_handle_watcher_gen(data, fd);
                if (!watcher_res) {
                    return watcher_res.code();
                }

                auto watcher = watcher_res.unwrap();
                watcher->start(revents & 0b11);
                data->m_curl_watcher->watchers.insert({fd, std::move(watcher)});

                auto self = data->m_curl_watcher->curl_res.find(curl);
                if (self != data->m_curl_watcher->curl_res.end()) {
                    self->second.watcher = watcher;
                }
            }
        }
        else if ((revents & CURL_POLL_REMOVE)) {
            auto mapped = data->m_curl_watcher->watchers.extract(fd);
            if (!mapped.empty() && mapped.mapped()) {
                data->self->stop_watcher(mapped.mapped());
            }
        }

        return 0;
    }
    catch (std::exception const &e) {
        manapi_log_error("%s:%s failed due to %s", "eventloop", "handle_curl_socket", e.what());
        return -1;
    }
}

static int curl_handle_close_socket (void *cbp, curl_socket_t socket) {
    auto data = static_cast<event_loop_data_t *>(cbp);
    auto watcher_data = data->m_curl_watcher->watchers.extract(static_cast<socket_t>(socket));
    if (!watcher_data.empty() && watcher_data.mapped()) {
        data->self->stop_watcher(watcher_data.mapped());
    }
    manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "curl close sock: %d", socket);
    rt::close_descriptor(static_cast<socket_t>(socket));
    return 0;
}
#endif
} /* namespace manapi */

void manapi::event_loop::stop_watcher(std::shared_ptr<ev::tcp> s) MANAPICORE_NOEXCEPT {
    if (!s) return;
    auto data = static_cast<ev::internal::tcp_ctx *>(s->data());
    if (data->type == 0) {
        s->unbind(+[] (uv_handle_t *s) -> void {
             auto data = static_cast<ev::internal::tcp_connection_ctx *>(s->data);
             if (data->close_cb) { data->close_cb(data->m_s); }
             s->data = nullptr;
             if (data) { data->m_s.reset(); delete data; }
         });
    }
    else {
        s->unbind(+[] (uv_handle_t *s) -> void {
            auto data = static_cast<ev::internal::tcp_accept_ctx *>(s->data);
            if (data->close_cb) { data->close_cb(data->m_s); }
            s->data = nullptr;
            if (data) { data->m_s.reset(); delete data; }
        });
    }
}

const std::shared_ptr<manapi::event_task_pool> &manapi::event_loop::task_pool() const MANAPICORE_NOEXCEPT {
    return this->m_data->m_task_pool;
}

#if MANAPICORE_CURL_DEPENDENCY
manapi::status manapi::event_loop::watch_curl(void * shared_curl, std::move_only_function<void(int result)> cb) MANAPICORE_NOEXCEPT {
    auto &curl = *static_cast<std::shared_ptr<CURL> *> (shared_curl);
    /* add */
    if (CURLE_OK != curl_easy_setopt (curl.get(), CURLOPT_OPENSOCKETFUNCTION, manapi::curl_handle_open_socket))
        return status_invalid_argument ("watch_curl:curl_easy_setopt failed");
    if (CURLE_OK != curl_easy_setopt (curl.get(), CURLOPT_OPENSOCKETDATA, this->m_data.get()))
        return status_invalid_argument ("watch_curl:curl_easy_setopt failed");

    if (CURLE_OK != curl_easy_setopt (curl.get(), CURLOPT_CLOSESOCKETFUNCTION, manapi::curl_handle_close_socket))
        return status_invalid_argument ("watch_curl:curl_easy_setopt failed");
    if (CURLE_OK != curl_easy_setopt (curl.get(), CURLOPT_CLOSESOCKETDATA, this->m_data.get()))
        return status_invalid_argument ("watch_curl:curl_easy_setopt failed");

    try {

        ev::internal::curl_res_value_t curl_res_value{};
        curl_res_value.self = curl;
        curl_res_value.finish = std::move(cb);
        if (!this->m_data->m_curl_watcher->curl_res.insert({curl.get(), std::move(curl_res_value)}).second)
            return status_already_exists("duplicate");

        CURLMcode const mcode = curl_multi_add_handle(this->m_data->m_curl_watcher->curl_multi.get(), curl.get());

        if (mcode != CURLM_OK) {
            this->m_data->m_curl_watcher->curl_res.erase(curl.get());
            manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "curl_multi_add_handle() using %p returned %d",
                curl.get(), static_cast<int>(mcode));
            return status_invalid_argument("curl_multi_add_handle failed");
        }
    }
    catch (std::exception const &e) {
        manapi_log_error("%s due to %s", "watch_curl:Failed", e.what());
        return manapi::status_unknown("watch_curl:Failed");
    }

    return manapi::status_ok();
}

manapi::status manapi::event_loop::unwatch_curl(void * shared_curl) MANAPICORE_NOEXCEPT {
    auto &curl = *static_cast<std::shared_ptr<CURL> *> (shared_curl);
    /* remove */
    auto curl_data = this->m_data->m_curl_watcher->curl_res.extract(curl.get());
    if (curl_data.empty()) {
        /** already was removed */
        return manapi::status_ok();
    }

    CURLMcode const mcode = curl_multi_remove_handle(this->m_data->m_curl_watcher->curl_multi.get(), curl.get());

    if (mcode != CURLM_OK) {
        manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "curl_multi_remove_handle() using %p returned %d", curl.get(),
            static_cast<int>(mcode));
        return status_invalid_argument("curl_multi_remove_handle failed");
    }

    auto &mapped = curl_data.mapped();
    if (mapped.watcher) {
        this->stop_watcher(curl_data.mapped().watcher);
    }

    try {
        mapped.finish(CURLE_ABORTED_BY_CALLBACK);
    }
    catch (std::exception const &e) {
        manapi_log_error("%s: %s failed due to %s", "curl", "mapped.finish", e.what());
    }

    return manapi::status_ok();
}

manapi::status manapi::event_loop::pause_watch_curl(void * shared_curl) MANAPICORE_NOEXCEPT {
    try {
        auto &curl = *static_cast<std::shared_ptr<CURL> *> (shared_curl);
        /* pause */

        const auto rhs = curl_easy_pause(curl.get(), CURLPAUSE_ALL);
        if (CURLE_OK != rhs) {
            manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "curl_easy_pause() using %p returned %d",
                             curl.get(), static_cast<int>(rhs));
            return status_invalid_argument("curl_easy_pause failed");
        }
        return status_ok();
    }
    catch (...) {
        return manapi::status_resource_exhausted();
    }
}

manapi::status manapi::event_loop::unpause_watch_curl(void *shared_curl) MANAPICORE_NOEXCEPT {
    try {
        auto &curl = *static_cast<std::shared_ptr<CURL> *> (shared_curl);

        /* unpause */
        const auto rhs = curl_easy_pause(curl.get(), CURLPAUSE_CONT);

        if (CURLE_OK != rhs) {
            manapi_log_trace(manapi::debug::LOG_TRACE_MEDIUM, "curl_easy_pause() using %p returned %d", curl.get(),
                             static_cast<int>(rhs));
            return status_invalid_argument(curl_easy_strerror(rhs));
        }

        return manapi::status_ok();
    }
    catch (...) {
        return manapi::status_resource_exhausted();
    }
}
#endif

void manapi::event_loop::interrupt(int sig) MANAPICORE_NOEXCEPT {
    bool flg = true;
    if (sig < 0) { sig = -sig; flg = false; }
    std::unique_lock <std::mutex> lk (event_loop::m_stop_mx, std::try_to_lock);
    if (!lk.owns_lock()) {
        manapi_log_trace(debug::LOG_TRACE_LOW, "interrupt:try_to_lock failed");
        switch (sig) {
            case SIGABRT:
            case SIGTERM:
            case SIGINT: break;
            /* well well well */
            default: print_stacktrace (); std::quick_exit(1); return;
        }
        if (flg) {
            try {
                auto current = manapi::rt::try_current();
                if (current) {
                    current->task_pool()->append_task([sig] ()
                        -> void { manapi::event_loop::interrupt(-sig); });
                    return;
                }
            }
            catch (std::exception const &e) {
                manapi_log_error ("%s failed due to %s", "interrupt:new task", e.what());
                print_stacktrace();
                std::quick_exit(1);
                return;
            }
        }
        lk.lock();
    }

    auto prev = event_loop::m_interrupted.exchange(true);
    switch (sig) {
        case SIGABRT:
        case SIGTERM:
        case SIGINT:
            if (!prev)
                break;
            manapi_log_error("eventloop:2nd interrupt was received");
            /* well well well */
            [[fallthrough]];
        default:
            print_stacktrace ();
            std::quick_exit(1);
        return;
    }

    for (auto &m_loop :  manapi::event_loop::m_events) {
        if (auto rhs = m_loop.second->m_data->m_interrupted_watcher->send())
            manapi_log_error("%s:%s failed due to %s",
                "eventloop", "send interrupt signal", ev::strerror(rhs));
    }

    manapi::event_loop::m_events.clear();
}

//void manapi::event_loop::lock_mutex(const rt::shared_loop_thread &ctx, std::mutex &mx) MANAPICORE_NOEXCEPT {
//    if (ctx) {
//        auto &ev = ctx->eventloop();
//        while (true) {
//            auto trying_was_ok = ev->m_data->m_callback_watcher->adding_mcv.try_lock();
//
//            ev->custom_watcher_callback_async(ev->m_data->m_callback_watcher->adding_async);
//
//            if (mx.try_lock()) {
//                mx.unlock();
//                break;
//            }
//
//            std::lock_guard<std::mutex> lk (ev->m_data->m_callback_watcher->adding_mcv);
//        }
//    }
//    else {
//        mx.lock();
//    }
//}
//
//void manapi::event_loop::unlock_mutex (const rt::shared_loop_thread &ctx, std::mutex &mx) MANAPICORE_NOEXCEPT {
//    if (ctx) {
//        auto &ev = ctx->eventloop();
//        mx.unlock();
//        ev->m_data->m_callback_watcher->adding_mcv.unlock();
//    }
//    else {
//        mx.unlock();
//    }
//}

manapi::ev::status manapi::event_loop::run() MANAPICORE_NOEXCEPT {
    return this->run(manapi::ev::RUN_DEFAULT);
}

void manapi::event_loop::shutdown() MANAPICORE_NOEXCEPT {
    if (this->m_data->m_loop)
        ::uv_stop(this->m_data->m_loop.get());
}

manapi::ev::status manapi::event_loop::run(manapi::ev::run_modes mode) MANAPICORE_NOEXCEPT {
    manapi::ev::status status;

    if (this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING) {
        return manapi::status_aborted("event loop is stopping");
    }

    if (this->m_data->m_flags & EVENT_LOOP_FLAG_ACTIVE) {
        return manapi::status_already_exists("event loop is running");
    }

    if ((status = ::manapi__event_loop_register (event_loop::m_stop_mx, event_loop::m_events, this->shared_from_this()))) {
        try {
            assert(this->m_data->m_loop.get());
            this->m_data->m_flags |= EVENT_LOOP_FLAG_ACTIVE;
            if (mode == (manapi::ev::RUN_ONCE|manapi::ev::RUN_NOWAIT)) {
                ::manapi__event_loop_try_tasks(this->m_data->m_task_pool,
                                               this->m_data->m_prepare_tasks,
                                               this->m_data->m_idle_tasks);
            }
            ::uv_run(this->m_data->m_loop.get(), static_cast<uv_run_mode>(mode));
            this->m_data->m_flags ^= EVENT_LOOP_FLAG_ACTIVE;
        }
        catch (std::exception const &e) {
            manapi_log_error("%s failed due to %s", "eventloop", e.what());
            ::manapi__event_loop_unregister (event_loop::m_stop_mx, event_loop::m_events, this);

            status = ev::status_unknown("eventloop:Failed");
        }
    }

    return std::move(status);
}

bool manapi::event_loop::is_stopping() const MANAPICORE_NOEXCEPT {
    return this->m_data->m_flags & EVENT_LOOP_FLAG_STOPPING;
}

bool manapi::event_loop::is_active() const MANAPICORE_NOEXCEPT {
    return this->m_data->m_flags & EVENT_LOOP_FLAG_ACTIVE;
}

void manapi::event_loop::increase_deps() MANAPICORE_NOEXCEPT {
    std::lock_guard<std::mutex> lk (this->m_data->m_callback_watcher->adding_mx);
    assert(this->m_data->m_callback_watcher->adding_async);
    this->m_data->m_deps++;
}

void manapi::event_loop::decrease_deps() MANAPICORE_NOEXCEPT {
    std::lock_guard<std::mutex> lk (this->m_data->m_callback_watcher->adding_mx);
    assert(this->m_data->m_callback_watcher->adding_async);
    if (!--this->m_data->m_deps && uv_has_ref((uv_handle_t *)this->m_data->m_callback_watcher->adding_async->custom())) {
        this->m_data->m_callback_watcher->adding_async->unref();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::io>> manapi::event_loop::create_watcher_fd(int fd, ev::io_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::io>();
        auto ctx = std::make_unique<ev::internal::io_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (const auto rhs = w->bind(loop, fd))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);

        ctx->m_s = w;
        ctx->cb = std::move(callback);

        w->data(ctx.release());

        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::idle>> manapi::event_loop::create_watcher_idle(ev::idle_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::idle>();
        auto ctx = std::make_unique<ev::internal::idle_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        ctx->m_s = w;
        ctx->cb = std::move(callback);
        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::io>> manapi::event_loop::create_watcher_socket(socket_t sock, ev::io_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::io>();
        auto ctx = std::make_unique<ev::internal::io_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto const rhs = w->bind(loop, sock))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        ctx->m_s = w;
        ctx->cb = std::move(callback);
        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::async>> manapi::event_loop::create_watcher_async(ev::async_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::async>();
        auto ctx = std::make_unique<ev::internal::async_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        ctx->m_s = w;
        ctx->cb = std::move(callback);
        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::timer>> manapi::event_loop::create_watcher_timer(ev::timer_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::timer>();
        auto ctx = std::make_unique<ev::internal::timer_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);

        ctx->m_s = w;
        ctx->cb = std::move(callback);
        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::prepare>> manapi::event_loop::create_watcher_prepare(ev::prepare_cb callback) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::prepare>();
        auto ctx = std::make_unique<ev::internal::prepare_ctx>();

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop))
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);

        ctx->m_s = w;
        ctx->cb = std::move(callback);
        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::fs>> manapi::event_loop::create_watcher_fs(ev::fs_cb callback, manapi::cancel_token token) MANAPICORE_NOEXCEPT {
    try {
        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        auto w = std::make_shared<ev::fs>(loop);
        auto ctx = std::make_unique<ev::internal::fs_ctx>();

        if (token) {
            token.cancel_callback([w = std::weak_ptr (w)] () -> void {
                auto ww = w.lock();
                if (ww) {
                    manapi::rt::current()->eventloop()->stop_watcher(std::move(ww));
                }
            });
        }

        ctx->m_s = w;
        ctx->cb = std::move(callback);
        ctx->token = std::move(token);

        w->data(ctx.release());

        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::getaddrinfo>> manapi::event_loop::create_watcher_getaddrinfo(const char *node, const char *service, const addrinfo *hints, ev::getaddrinfo_cb callback, manapi::cancel_token token) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::getaddrinfo>();
        auto ctx = std::make_unique<ev::internal::getaddrinfo_ctx>();

        if (token) {
            token.cancel_callback([w = std::weak_ptr (w)] () -> void {
                auto ww = w.lock();
                if (ww)
                    manapi::rt::current()->eventloop()->stop_watcher(std::move(ww));
            });
        }

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop, node, service, hints)) {
            token.disable();
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        }

        ctx->m_s = w;
        ctx->cb = std::move(callback);
        ctx->token = std::move(token);

        w->data(ctx.release());

        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::getnameinfo>> manapi::event_loop::create_watcher_getnameinfo(const sockaddr *addr, int m_flags, ev::getnameinfo_cb callback, manapi::cancel_token token) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::getnameinfo>();
        auto ctx = std::make_unique<ev::internal::getnameinfo_ctx>();

        if (token) {
            token.cancel_callback([w = std::weak_ptr (w)] () -> void {
                auto ww = w.lock();
                if (ww)
                    manapi::rt::current()->eventloop()->stop_watcher(std::move(ww));
            });
        }

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop, addr, m_flags)) {
            token.disable();
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        }

        ctx->m_s = w;
        ctx->cb = std::move(callback);
        ctx->token = std::move(token);

        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::random>> manapi::event_loop::create_watcher_random(char *buff, std::size_t size, ev::random_cb callback, manapi::cancel_token token) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::random>();
        auto ctx = std::make_unique<ev::internal::random_ctx>();

        if (token) {
            token.cancel_callback([w = std::weak_ptr (w)] () -> void {
                manapi::rt::current()->eventloop()->stop_watcher(w.lock());
            });
        }

        auto const loop = this->m_data->m_loop.get();
        if (!loop)
            return ev::status_not_found("ev:loop");
        if (auto rhs = w->bind(loop, buff, size)) {
            token.disable();
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        }
        ctx->m_s = w;
        ctx->cb = std::move(callback);
        ctx->token = std::move(token);

        w->data(ctx.release());

        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::write>> manapi::event_loop::create_watcher_write(ev::tcp *conn, ev::write_cb callback, const ev::buff_t *bufs, uint32_t nbuf) MANAPICORE_NOEXCEPT {
    try {
        auto w = std::make_shared<ev::write>();
        auto ctx = std::make_unique<ev::internal::write_ctx>();
        if (auto rhs = w->bind(reinterpret_cast <ev::stream_t *>(conn->custom()), bufs, nbuf)) {
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        }
        ctx->m_s = w;
        ctx->write = std::move(callback);
        w->data(ctx.release());
        return w;
    }
    catch (std::exception const &) {
        return ev::status_resource_exhausted();
    }
}

manapi::ev::status_or<std::shared_ptr<manapi::ev::udp_send>> manapi::event_loop::create_watcher_udp_send(ev::udp *conn, ev::udp_send_cb callback, const ev::buff_t *bufs, uint32_t nbuf, sockaddr *addr) MANAPICORE_NOEXCEPT {
    try {
        auto ctx = std::make_unique<ev::internal::udp_send_ctx>(nullptr, std::move(callback));
        auto w = std::make_shared<ev::udp_send>();

        if (auto rhs = w->bind(conn->custom(), bufs, nbuf, addr))
            return ev::status_internal("eventloop:Bind failed", rhs);

        ctx->m_s = w;
        w->data(ctx.release());

        return w;
    }
    catch (std::bad_alloc const &) {
        return ev::status_resource_exhausted();
    }
    catch (std::exception const &e) {
        manapi_log_error("%s due to %s", "eventloop:Create watcher failed", e.what());
    }

    return manapi::ev::status_internal("eventloop:Create watcher failed", ev::ERR_UNKNOWN);
}

manapi::ev::status_or<manapi::ev::shared_work> manapi::event_loop::append_task(std::move_only_function<void(const ev::shared_work &w)> work, std::move_only_function<void(const ev::shared_work &w, int status)> after_work) MANAPICORE_NOEXCEPT {
    try {
        assert(work);

        auto w = std::make_shared<ev::work>();

        std::unique_ptr<ev::internal::work_ctx> data_ctx (new ev::internal::work_ctx{.m_s = w, .cb = std::move(work), .after_cb = std::move(after_work)});

        w->data(data_ctx.get());

        if (auto rhs = w->bind(this->loop())) {
            w->data(nullptr);
            return manapi::ev::status_invalid_argument("ev:Bind failed", rhs);
        }

        data_ctx.release();

        return w;
    }
    catch (std::exception const &) {
        return manapi::ev::status_resource_exhausted();
    }
}

void manapi::event_loop::stop_callback(const std::shared_ptr<ev::tcp> &s, ev::close_cb_t<ev::tcp> cb) {
    auto const data = static_cast<ev::internal::tcp_ctx*> (s->data());
    if (data) {
        data->close_cb = (std::move(cb));
    }
}

void manapi::event_loop::stop_callback(const std::shared_ptr<ev::udp> &s, ev::close_cb_t<ev::udp> cb) {
    auto const data = static_cast<ev::internal::udp_ctx*> (s->data());
    if (data) {
        data->close_cb = (std::move(cb));
    }
}

void manapi::event_loop::read_callback(const std::shared_ptr<ev::tcp> &s, ev::tcp_connection_cb cb) {
    auto const data = static_cast<ev::internal::tcp_connection_ctx *> (s->data());
    if (data) {
        data->read = std::move(cb);
    }
}

void manapi::event_loop::alloc_callback(const std::shared_ptr<ev::tcp> &s, ev::tcp_alloc_cb cb) {
    auto const m = static_cast<ev::internal::tcp_ctx *> (s->data());
    if (m && m->type == 0) {
        auto const data = static_cast<ev::internal::tcp_connection_ctx *> (m);
        data->alloc_cb = std::move(cb);
    }
}

MANAPICORE_EV_UNWATCHER(idle, idle_ctx)

MANAPICORE_EV_UNWATCHER(io, io_ctx);
MANAPICORE_EV_UNWATCHER2(udp, udp_ctx);
MANAPICORE_EV_UNWATCHER(async, async_ctx);
MANAPICORE_EV_UNWATCHER(check, check_ctx);
MANAPICORE_EV_UNWATCHER(timer, timer_ctx);
MANAPICORE_EV_UNWATCHER(prepare, prepare_ctx);

MANAPICORE_EV_CANCEL (fs, fs_ctx);
MANAPICORE_EV_CANCEL (getaddrinfo, getaddrinfo_ctx);
MANAPICORE_EV_CANCEL (getnameinfo, getnameinfo_ctx)
MANAPICORE_EV_CANCEL (random, random_ctx);

void manapi::event_loop::stop_watcher_ptr(ev::connect *w) MANAPICORE_NOEXCEPT {
    if (w) {
        auto s = w->custom();
        if (s->data) {
            /* otherwise it was cancelled */
            auto ss = static_cast<manapi::ev::internal::connect_tcp_ctx *> (s->data);
            MANAPICORE_EV_TRY_CALLBACK
            if (ss->cb)
                ss->cb(ss->tcp, ev::ERR_CANCELED);
            MANAPICORE_EV_CATCH_CALLBACK("connect")

            ss->cb = nullptr;
            ss->tcp = nullptr;
        }
    }
}

void manapi::event_loop::event_loop::stop_watcher_ptr(ev::write *w) MANAPICORE_NOEXCEPT {
    if (w) {
        std::unique_ptr<ev::internal::write_ctx> data (static_cast<ev::internal::write_ctx *>(w->data()));
        w->data(nullptr);
        w->unbind();
        if (data) {
            data->m_s.reset();
        }
    }
}

void manapi::event_loop::event_loop::stop_watcher_ptr(ev::udp_send *w) MANAPICORE_NOEXCEPT {
    if (w) {
        std::unique_ptr<ev::internal::udp_send_ctx> data {static_cast<ev::internal::udp_send_ctx *>(w->data())};
        w->data( nullptr);
        w->unbind();
        if (data) {
            data->m_s.reset();
        }
    }
}

bool manapi::event_loop::has_stop_callback(const std::shared_ptr<ev::tcp> &s) {
    auto const data = static_cast<ev::internal::udp_ctx*> (s->data());
    if (data) { return !!data->close_cb; }
    return false;
}

bool manapi::event_loop::has_stop_callback(const std::shared_ptr<ev::udp> &s) {
    auto const data = static_cast<ev::internal::udp_ctx*> (s->data());
    if (data) { return !!data->close_cb; }
    return false;
}

manapi::future<manapi::ev::status> manapi::event_loop::wait_task ( std::move_only_function< void ( const std::atomic<bool> & ) > cb, manapi::cancel_token token) {
    using promise = manapi::rt::promise_sync<void>;

    struct data_t {
        std::move_only_function< void ( const std::atomic<bool> & ) > *cb;
        manapi::cancel_token *token;
        manapi::ev::status st;
        manapi::ev::shared_async w;
        std::atomic<bool> is_cancelled;

        ~data_t () {
            this->token->disable();
            manapi::rt::eventloop()->stop_watcher(std::move(this->w));
        }
    };

    struct worker_locker_t {
        manapi::ev::async *m_w;

        worker_locker_t(manapi::ev::async *w) : m_w(w) {
            auto& ctx = manapi::rt::eventloop();
            int rhs;

            if (ctx->m_data->m_idle_worker_tasks && (rhs = ctx->m_data->m_idle_worker_tasks->stop())) {
                manapi_log_error(manapi::ev::strerror(rhs));
            }
        }

        ~worker_locker_t() {
            auto &ctx = manapi::rt::eventloop();
            int rhs;

            if (ctx->m_data->m_idle_worker_tasks && (rhs = ctx->m_data->m_idle_worker_tasks->start()))
                manapi_log_error(manapi::ev::strerror(rhs));

            if ((rhs = this->m_w->send())) {
                manapi_log_error(manapi::ev::strerror(rhs));
            }
        }
    };

    data_t data ( &cb, &token, manapi::ev::status_unknown("wait_task:failed") );

    if (token.contains_cancel_callback()) {
        token.cancel_callback([&data] ()
            -> void { data.is_cancelled.store(true); });
    }

    co_await promise ( [&data](promise::resolve_t resolve) -> void {
        data.w = manapi::rt::eventloop()->create_watcher_async( [resolve] (const manapi::ev::shared_async &)
             -> void { resolve(); } ).unwrap();

        manapi::rt::worker_pool()->append_task( [&data] ()
               -> void {
            worker_locker_t worker_locker (data.w.get());

            (*data.cb) ( data.is_cancelled );
            data.st = manapi::ev::status_ok();
        });
    });

    co_return std::move(data.st);
}

manapi::future<manapi::ev::status> manapi::event_loop::wait_async_task ( std::move_only_function< manapi::future<> ( const std::atomic<bool> & ) > cb, manapi::cancel_token token) {
    using promise = manapi::rt::promise_sync<void>;

    struct data_t {
        std::move_only_function< manapi::future<> ( const std::atomic<bool> & ) > *cb;
        manapi::cancel_token *token;
        manapi::ev::status st;
        manapi::ev::shared_async w;
        std::atomic<bool> is_cancelled;

        ~data_t () {
            this->token->disable();
            manapi::rt::eventloop()->stop_watcher(std::move(this->w));
        }
    };

    class data_worker_t {
    public:
        data_worker_t (data_t *p) : m_data(p) {
            if (!this->m_data) return;
            auto& ctx = manapi::rt::eventloop();
            int rhs;

            if (ctx->m_data->m_idle_worker_tasks && (rhs = ctx->m_data->m_idle_worker_tasks->stop())) {
                manapi_log_error(manapi::ev::strerror(rhs));
            }
        }

        ~data_worker_t() {
            if (!this->m_data) return;
            auto &ctx = manapi::rt::eventloop();
            int rhs;

            if (ctx->m_data->m_idle_worker_tasks && (rhs = ctx->m_data->m_idle_worker_tasks->start())) {
                manapi_log_error(manapi::ev::strerror(rhs));
            }

            if ((rhs = this->m_data->w->send())) {
                manapi_log_error(manapi::ev::strerror(rhs));
            }
        }

        data_worker_t (data_worker_t &&n) MANAPICORE_NOEXCEPT {
            this->m_data = n.m_data;
            n.m_data = nullptr;
        }

        data_worker_t &operator= (data_worker_t &&n) MANAPICORE_NOEXCEPT {
            if (this != &n) {
                this->m_data = n.m_data;
                n.m_data = nullptr;
            }
            return *this;
        }

        MANAPICORE_NODISCARD data_t *get () const { return this->m_data; }
    private:
        data_t *m_data;
    };

    data_t data ( &cb, &token, manapi::ev::status_unknown("wait_task:failed") );

    if (token.contains_cancel_callback()) {
        token.cancel_callback([&data] ()
              -> void { data.is_cancelled.store(true); });
    }

    co_await promise ( [&data](promise::resolve_t resolve) -> void {
        data.w = manapi::rt::eventloop()->create_watcher_async( [resolve] (const manapi::ev::shared_async &)
              -> void { resolve(); } ).unwrap();

        manapi::rt::worker_pool()->append_task( [&data] ()
                 -> void {
            data_worker_t worker_data (&data);
            manapi::rt::run([worker_data = std::move(worker_data)]() -> manapi::future<> {
                auto data = worker_data.get();
                co_await (*data->cb)(data->is_cancelled);
                data->st = manapi::ev::status_ok();
            });
        });
    });

    co_return std::move(data.st);
}

bool manapi::event_loop::is_worker() const MANAPICORE_NOEXCEPT {
    return this->m_data->m_flags & EVENT_LOOP_FLAG_WORKER_THREAD;
}

int manapi::curl_timeout_socket (void *, long timeout_ms, void *userp) MANAPICORE_NOEXCEPT {
    auto data = static_cast<manapi::event_loop_data_t *> (userp);

    if (timeout_ms < 0) {
        return 0;
    }

    auto res = data->m_curl_watcher->timeout_watcher.again( static_cast<std::size_t>(timeout_ms) );
    if (!res.ok()) {
        manapi_log_error(res.msg().data());
        return 1;
    }

    return 0;
}
