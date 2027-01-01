#include <fcntl.h>

#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/rt/ManapiSocket.hpp>
#include "../detail/ManapiUtils.hpp"

#if defined(__unix__)||defined(__APPLE__)
#   include <arpa/inet.h>
#   include <netinet/tcp.h>
#   include <netdb.h>
#   include <error.h>
#endif
#if defined(_WIN32)
#   define NOMINMAX
#   define WIN32_LEAN_AND_MEAN
#   include <windows.h>
#   include <winsock2.h>
#   include <ws2tcpip.h>
#endif


static manapi::ev::io_cb manapi__pio_ready_mk(int flags, manapi::socket_t,manapi::rt::promise_sync<manapi::ev::status_or<int>>::resolve_t resolve, manapi::cancel_token cancellation) {
    try {
        return [flags, resolve = std::move(resolve), cancellation = std::move(cancellation)]
            (const std::shared_ptr<manapi::ev::io> &w, int status, int revents) mutable
                -> void {
            cancellation.disable();

            manapi::rt::current()->eventloop()->stop_watcher(w);

            if (!status && (revents & flags)) {
                resolve(revents);
            } else {
                resolve(manapi::ev::status_internal("io ready failed", status));
            }
        };
    }
    catch (std::exception const &) {
        return nullptr;
    }
}

static void manapi__pio_ready (manapi::socket_t fd, int flags, manapi::ev::io_cb cb, const manapi::rt::promise_sync<manapi::ev::status_or<int>>::resolve_t &resolve, manapi::cancel_token cancellation) MANAPICORE_NOEXCEPT {
    if (!cb)
        goto err;

    try {
        auto wres = manapi::rt::current()->eventloop()->create_watcher_socket(fd, std::move(cb));

        if (!wres)
            goto err;

        auto w = wres.unwrap();

        if (cancellation.contains_cancel_callback()) {
            cancellation.cancel_callback([w, resolve] () mutable
                -> void {
                    auto res_stop = w->stop();
                    assert(!res_stop);
                    (void) res_stop; // used only by the assert, which NDEBUG removes
                    manapi::rt::current()->eventloop()->stop_watcher(w);
                    resolve (manapi::ev::status_cancelled("socket i/o operation has been cancelled"));
                });
        }

        /** bind watcher */
        if(w->start(flags)) {
            manapi::rt::current()->eventloop()->stop_watcher(std::move(w));
            goto err;
        }
        return;
    }
    catch (std::exception const &e) {
        manapi_log_trace("%s failed due to %s", "io", e.what());
    }
    err: resolve (manapi::ev::status_internal("io:something gets wrong", manapi::ev::ERR_UNKNOWN));
}

#if MANAPICORE_NONUNIX

#endif

void manapi::rt::set_non_blocking(socket_t fd) MANAPICORE_NOEXCEPT {
#ifdef _WIN32
    u_long arg = 1;
    ioctlsocket(fd, FIONBIO, &arg);
#else
    int flgs = fcntl(fd, F_GETFL, 0);
    flgs |= O_NONBLOCK;
    fcntl(fd, F_SETFL, flgs);
#endif
}

manapi::status_or<manapi::socket_t> manapi::rt::create_socket(int family, int protocol, int socktype) MANAPICORE_NOEXCEPT {
    socket_t fd = socket(family, socktype, protocol);
    if (fd < 0) {
        manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "%s fd=%d", "socket() failed", fd);
        return manapi::status_internal("socket() failed");
    }

#ifdef _WIN32
    char param_true = 1;
#else
    int param_true = 1;
#endif
    (void) 0;

    if (0 > setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &param_true, sizeof(param_true))) {
        manapi_log_trace(manapi::debug::LOG_TRACE_HIGH, "%s fd=%d", "setsockopt(): SO_REUSEADDR failed", fd);
        return manapi::status_internal("setsockopt(): SO_REUSEADDR failed");
    }

    if (protocol == IPPROTO_TCP) {
        // if (0 > setsockopt(fd, protocol, TCP_NODELAY, &param_true, sizeof(param_true)))
    }

    set_non_blocking(fd);

    return fd;
}

void manapi::rt::close_descriptor(socket_t fd) MANAPICORE_NOEXCEPT {
#if MANAPICORE_NONUNIX
    ::closesocket(fd);
#else
    ::close(fd);
#endif
}

manapi::future<manapi::ev::status_or<int>> manapi::rt::custom_ready(int flags, socket_t fd) {
    typedef manapi::rt::promise_sync<manapi::ev::status_or<int>> promise;
    co_return co_await promise ([flags, fd] (promise::resolve_t resolve, promise::reject_t) -> void {
        auto cb = manapi__pio_ready_mk(flags, fd, resolve, nullptr);
        auto wres = rt::current()->eventloop()->create_watcher_socket(fd, std::move(cb));
        if (!wres) {
            resolve(wres.err());
            return;
        }
        auto s = wres.unwrap();
        s->start(flags);
    });
}

manapi::future<manapi::ev::status> manapi::rt::read_ready(socket_t fd) {
    co_return (co_await custom_ready(ev::READ, fd)).err();
}

manapi::future<manapi::ev::status> manapi::rt::write_ready(socket_t fd) {
    co_return (co_await custom_ready(ev::WRITE, fd)).err();
}

manapi::future<manapi::ev::status_or<int>> manapi::rt::custom_ready(int flags, socket_t fd, cancel_token cancellation) {
    using promise = promise_sync<manapi::ev::status_or<int>>;

    auto res = co_await  promise([flags, fd, cancellation] (promise::resolve_t resolve, promise::reject_t) mutable -> void {
        auto cb = manapi__pio_ready_mk(flags, fd, resolve, cancellation);
        manapi__pio_ready(fd, flags, std::move(cb), resolve, std::move(cancellation));
    });

    /** already */
    cancellation.cancel();
    co_return std::move(res);
}

manapi::future<manapi::ev::status> manapi::rt::read_ready(socket_t fd,cancel_token cancellation) {
    co_return (co_await custom_ready(ev::READ, fd, std::move(cancellation))).err();
}

manapi::future<manapi::ev::status> manapi::rt::write_ready(socket_t fd,cancel_token cancellation) {
    co_return (co_await custom_ready(ev::WRITE, fd, std::move(cancellation))).err();
}

socklen_t manapi::rt::socklen(const sockaddr *addr) MANAPICORE_NOEXCEPT {
    if (addr->sa_family == ev::IPv4) {
        return sizeof (sockaddr_in);
    }
    if (addr->sa_family == ev::IPv6) {
        return sizeof (sockaddr_in6);
    }

    return sizeof (sockaddr_storage);
}
