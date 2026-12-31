#pragma once

#include <memory>

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/worker/ManapiHttp3Worker.hpp>
#include <manapicore/ManapiUtils.hpp>

#if defined( MANAPICORE_NGHTTP3_DEPENDENCY ) && MANAPICORE_NGHTTP3_DEPENDENCY && false

namespace manapi::io::worker {
    struct ng_wrk_http3_ctx_global_t;

    struct ng_wrk_http3_ctx_t;

    manapi::status ng_wrk_http3_global_init (manapi::io::worker::wrk_interface_global_t *global, manapi::io::worker::interface_worker *w) MANAPICORE_NOEXCEPT;
}

#endif