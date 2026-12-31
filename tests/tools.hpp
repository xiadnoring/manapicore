#pragma once

#ifdef MANAPICORE_BUILD_SHARED_LIBS
#   undef MANAPICORE_BUILD_SHARED_LIBS
#endif

#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiProcess.hpp>
#include <manapicore/text/ManapiString.hpp>
#include <manapicore/json/ManapiJson.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/rt/ManapiEasyCancelToken.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/rt/ManapiEventLoop.hpp>

#define HTTP1PORT "8888"
#define HTTP2PORT "8887"
#define MANAPICORE_TESTS_MAIN UTEST_STATE(); \
int main(int argc, const char *const argv[]) { \
    try { manapi::init_tools::init_log_trace(manapi::debug::trace_level::LOG_TRACE_LOW); }\
    catch (...) { manapi::init_tools::init_log_trace(manapi::debug::LOG_TRACE_NONE); }\
    manapi::runtime::set_fs_threadpool_size(2); \
    manapi::runtime::block_signals (manapi::runtime::blocked_signals()); \
    return utest_main(argc, argv); \
}

inline manapi::rt::shared_runtime init_ctx (int *utest_result, std::size_t timout_in_ms = 30000, std::size_t threads = 0) {
    auto ctx = manapi::runtime::create(threads).unwrap();
    /* task killer */
    ctx->timer_pool()->append_interval_sync(timout_in_ms, manapi::TIMER_DEFAULT,[utest_result, timout_in_ms, flg = bool(false)] (manapi::timer t) mutable -> void {
        manapi_log_error("timeout in %zu ms was reached", timout_in_ms);
        *utest_result = UTEST_TEST_FAILURE;
        if (manapi::runtime_exists()) {
            manapi_log_debug("Active handles:");
            ::uv_print_all_handles(manapi::rt::current()->eventloop()->loop(), stdout);
        }
        if (flg) {
            exit(-1);
        }
        flg = true;
        manapi::rt::run(manapi::rt::current()->stop());
    }).unwrap();
    return ctx;
}

inline void send_stop () {
    manapi::rt::task_pool()->append_task([] ()
        -> void {  manapi::rt::eventloop()->send_stop( manapi::stop_token() ); });
}

inline void wait_ctx (manapi::rt::shared_runtime ctx) {
    ctx->run([] (std::function<void()> bind) -> void {

        bind();
    });
}

//
//inline std::shared_ptr<manapi::io::http::server> init_router (manapi::json cnf, std::move_only_function<manapi::future<>()> cb) {
//    using http = manapi::io::http::server;
//
//    auto server = manapi::io::http::server_ctx::create();
//    auto router = manapi::io::http::server::create(server.unwrap()).unwrap();
//
//    router->GET ("/", [] (http::req &req, http::uresp resp) -> void {
//        resp->text("Hello, World!");
//    }).unwrap();
//
//    manapi::rt::run ([router, cnf, cb = std::move(cb)] () mutable -> manapi::future<> {
//        std::string certkey;
//        std::string certpem;
//
//        std::string current = manapi::io::fs::path::current_path();
//        while (true) {
//            auto st = co_await manapi::io::fs::exists(manapi::io::fs::path::join(current, "examples", "self-signed-ssl"));
//            if (st.ok()) {
//                if (st.unwrap())
//                    break;
//            }
//            else {
//                st.err().log();
//            }
//            current = manapi::io::fs::path::join(current, "..");
//            if (!current.contains(manapi::io::fs::path::delimiter)) {
//                manapi_log_error("!!! failed to find self-signed-ssl !!!");
//                co_await manapi::rt::current()->stop();
//                break;
//            }
//        }
//        current = manapi::io::fs::path::join(current, "examples", "self-signed-ssl");
//
//        manapi::json config = {
//            {"pools", manapi::json::array()}
//        };
//        if (cnf.contains("http1") && cnf["http1"].cast_bool().as_bool()) {
//            config["pools"].push_back({
//                {"address", "127.0.0.1"},
//                {"port", HTTP1PORT},
//                {"http", manapi::json::array("1.1")},
//                {"transport", "tcp"},
//                {"tcp_no_delay", true},
//                {"simultaneous_accepts", true},
//                {"buffer_size", 4096},
//                {"ssl", {
//                    {"verify_peer", false},
//                    {"key", manapi::io::fs::path::join(current, "cert.key")},
//                    {"cert", manapi::io::fs::path::join(current, "cert.crt")},
//                    {"ticket", false},
//                    {"enable", true}
//                }},
//                {"max_buffer_stack", 2},
//                {"max_merge_buffer_stack", 1},
//                {"max_connections", 2},
//                {"max_connections_by_ip", 2},
//                {"keep_alive", 0},
////                {"speed_check_delay", 1},
////                {"speed_stream_check_delay", 1}
//            });
//
//            if (cnf.contains("http1_cnf") && cnf["http1_cnf"].is_object()) {
//                auto &custom = cnf["http1_cnf"];
//                for (auto & it : custom.entries())
//                    config["pools"].as_array().back()[it.first] =  std::move(it.second);
//            }
//        }
//        if (cnf.contains("http2") && cnf["http2"].cast_bool().as_bool()) {
//            config["pools"].push_back({
//                {"address", "127.0.0.1"},
//                {"port", HTTP2PORT},
//                {"http", manapi::json::array("2")},
//                {"transport", "tls"},
//                {"ssl", {
//                    {"verify_peer", false},
//                    {"key", manapi::io::fs::path::join(current, "cert.key")},
//                    {"cert", manapi::io::fs::path::join(current, "cert.crt")},
//                    {"ticket", false},
//                    {"enable", true}
//                }},
//                {"max_concurrent_streams", 6},
//                {"tcp_no_delay", true},
//                {"simultaneous_accepts", true},
//                {"buffer_size", 4096},
//                {"max_buffer_stack", 2},
//                {"max_merge_buffer_stack", 1},
//                {"max_connections", 100},
//                {"max_connections_by_ip", 100},
//                {"keep_alive", 0}
//            });
//
//            if (cnf.contains("http2_cnf") && cnf["http2_cnf"].is_object()) {
//                auto &custom = cnf["http2_cnf"];
//                for (auto & it : custom.entries())
//                    config["pools"].as_array().back()[it.first] =  std::move(it.second);
//            }
//        }
//        auto res = co_await router->config_object (config);
//        res.unwrap();
//
//        res = co_await router->start();
//        res.unwrap();
//
//        co_await cb();
//
//        co_await manapi::rt::current()->stop();
//    });
//
//    return router;
//}