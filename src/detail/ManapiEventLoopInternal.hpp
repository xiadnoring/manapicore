#pragma once

/**
 * @file ManapiEventLoopInternal.hpp
 * @brief INTERNAL: event_loop private implementation (pimpl).
 * Never include from public headers; never installed.
 */

#include <atomic>
#include <mutex>
#include <map>
#include <unordered_map>
#include <memory>

#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/rt/ManapiEventStructures.hpp>
#include <manapicore/log/ManapiLogger.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include "./ManapiEventStructuresInternal.hpp"

namespace manapi::ev::internal {
#if MANAPICORE_CURL_DEPENDENCY
    struct curl_res_value_t;
    struct curl_watcher_t;
#endif
    struct request_callback_t;
}

namespace manapi {
    struct event_loop_finish_cb_data_t {
        std::move_only_function<void(manapi::stop_token)> cb;
        manapi::stop_token token;
        uint32_t refcnt;
    };

    struct event_loop_data_t {
        /* back pointer to the owning event_loop */
        event_loop *self{nullptr};

        int m_flags{0};

        std::shared_ptr<event_task_pool> m_task_pool;

        std::unique_ptr<uv_loop_t> m_loop;

        std::shared_ptr<worker_pool> m_taskpool;

        std::unordered_map <std::size_t, int> m_finish_ids_cbs;

        std::map <std::pair <int, std::size_t>, manapi::reference<event_loop_finish_cb_data_t>> m_finish_cbs;

        std::map <std::size_t, std::move_only_function<void()>> m_clean_up_cbs;

        std::size_t m_callback_last_id{0};

        std::shared_ptr<ev::async> m_interrupted_watcher;

#if MANAPICORE_CURL_DEPENDENCY
        std::unique_ptr<ev::internal::curl_watcher_t> m_curl_watcher;
#endif

        std::unique_ptr<ev::internal::request_callback_t> m_callback_watcher;

        std::shared_ptr<ev::idle> m_idle_tasks;

        std::shared_ptr<ev::idle> m_idle_worker_tasks;

        std::shared_ptr<ev::prepare> m_prepare_tasks;

        std::shared_ptr<manapi::logger> m_logger;

        std::size_t m_deps{0};

        manapi::stop_token m_stopping;

        manapi::stop_token *m_stopping_last{nullptr};
    };
}
