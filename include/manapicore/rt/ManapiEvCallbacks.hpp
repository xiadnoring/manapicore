#pragma once

/**
 * @file manapicore/rt/ManapiEvCallbacks.hpp
 * @brief libuv watcher callback typedefs, grouped by watcher kind
 */

#include <functional>
#include <memory>

#include "ManapiEventStructures.hpp"

namespace manapi::ev {
    /* ------------------------- callbacks: tcp ------------------------- */

    /** alloc callback: provide a buffer for the incoming tcp data */
    typedef std::move_only_function<void(const ev::shared_tcp &, size_t suggested_size, ev::buff_t* buf)> tcp_alloc_cb;

    /** connection callback: incoming tcp data */
    typedef std::move_only_function<void(const ev::shared_tcp &, ssize_t nread, const uv_buf_t *buf)> tcp_connection_cb;

    /** accept callback: new incoming connection */
    typedef std::move_only_function<void(const ev::shared_tcp &w, int status)> tcp_accept_cb;

    /** connect callback: outgoing connection result */
    typedef std::move_only_function<void(const ev::shared_tcp &, int status)> connect_tcp_cb;

    /* ------------------------- callbacks: udp ------------------------- */

    /** alloc callback: provide a buffer for the incoming udp data */
    typedef std::move_only_function<void(const ev::shared_udp &, size_t suggested_size, ev::buff_t* buf)> udp_alloc_cb;

    /** recv callback: incoming udp datagram */
    typedef std::move_only_function<void(const ev::shared_udp &, ssize_t nread, const uv_buf_t *buf, const sockaddr *addr, unsigned m_flags)> udp_cb;

    /** send callback: udp send result */
    typedef std::move_only_function<void(const ev::shared_udp_send &, int status)> udp_send_cb;

    /* ------------------------ callbacks: generic ---------------------- */

    /** io callback: fd/socket events (revents & POLLIN/POLLOUT) */
    typedef std::move_only_function<void(const ev::shared_io &, int status, int revents)> io_cb;

    typedef std::move_only_function<void(const ev::shared_async &)> async_cb;

    typedef std::move_only_function<void(const ev::shared_timer &)> timer_cb;

    typedef std::move_only_function<void(const ev::shared_prepare &)> prepare_cb;

    typedef std::move_only_function<void(const ev::shared_check &)> check_cb;

    typedef std::move_only_function<void(const ev::shared_idle &)> idle_cb;

    typedef std::move_only_function<void(const ev::shared_write &, int status)> write_cb;

    typedef std::move_only_function<void(const ev::shared_random &w, int status, void *buff, std::size_t size)> random_cb;

    typedef std::move_only_function<void(const ev::shared_getaddrinfo &w, int status, struct addrinfo *res)> getaddrinfo_cb;

    typedef std::move_only_function<void(const ev::shared_getnameinfo &w, int status, const char *hostname, const char *service)> getnameinfo_cb;

    typedef std::move_only_function<void(const ev::shared_work &w)> work_cb;

    typedef std::move_only_function<void(const ev::shared_work &w, int status)> after_work_cb;

    /* -------------------------- callbacks: fs ------------------------- */

    typedef std::move_only_function<bool(const ev::shared_fs &)> fs_cb;

    /** close callback for any watcher */
    template<typename T>
    using close_cb_t = std::move_only_function<void(const std::shared_ptr<T> &)>;
}
