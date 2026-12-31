#pragma once

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/rt/ManapiCancelToken.hpp>

namespace manapi::rt {
    manapi::status_or<socket_t> create_socket (int family, int protocol, int socktype) MANAPICORE_NOEXCEPT;

    void close_descriptor (socket_t fd) MANAPICORE_NOEXCEPT;

    void set_non_blocking (socket_t fd) MANAPICORE_NOEXCEPT;

    manapi::future<manapi::ev::status_or<int>> custom_ready (int flags, socket_t fd);

    manapi::future<manapi::ev::status> read_ready (socket_t fd);

    manapi::future<manapi::ev::status> write_ready (socket_t fd);

    manapi::future<manapi::ev::status_or<int>> custom_ready (int flags, socket_t fd, cancel_token cancellation);

    manapi::future<manapi::ev::status> read_ready (socket_t fd, cancel_token cancellation);

    manapi::future<manapi::ev::status> write_ready (socket_t fd, cancel_token cancellation);

    socklen_t socklen (const sockaddr *addr) MANAPICORE_NOEXCEPT;
}
