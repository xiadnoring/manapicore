#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiProcess.hpp>
#include <manapicore/io/ManapiFetch2.hpp>
#include <manapicore/text/ManapiString.hpp>
#include <manapicore/json/ManapiJson.hpp>
#include <manapicore/rt/ManapiEasyCancelToken.hpp>

#include "./utest.h"
#include "./tools.hpp"


#if defined(MANAPICORE_FETCH_SUPPORT) && false

UTEST (http_and_fetch, keep_alive_1) {
    using http = manapi::io::http::server;

//    manapi::init_tools::init_log_trace( manapi::debug::LOG_TRACE_HARD );
//    manapi::init_tools::enable_log_name( "all", true );

    auto ctx = init_ctx(utest_result, 40000);
    auto router = init_router({
        {"http1", true},
        {"http1_cnf", {
            {"keep_alive", 5},
            {"speed_check_delay", 1},
            {"speed_check_bytes", 100000000}
        }}
    }, [&] () -> manapi::future<> {
        for (int i = 0; i < 2; i++) {
            if (i) {
                co_await manapi::rt::delay{1500};
            }
            manapi::json jparams = {
                {"method", "GET"}
            };

            auto fetch_res = co_await manapi::io::fetch2::fetch("http://127.0.0.1:" HTTP1PORT "/keep_alive", std::move(jparams));

            manapi_log_trace2 ("manapicore::fetch", "fetch2:response finish#3");
            auto fetch = fetch_res.unwrap();
            manapi_log_trace2 ("manapicore::fetch", "fetch2:response finish#4");
#define return co_return
            ASSERT_TRUE_MSG((fetch->ok()), "check response status");
#undef return
            manapi_log_trace2 ("manapicore::fetch", "fetch2:response finish#5");

            auto text_res = co_await fetch->text();
            auto text = text_res.unwrap();

#define return co_return
            ASSERT_TRUE_MSG((text == "OK"), "check response message");
#undef return
        }

    });

    router->GET("keep_alive", [] (http::req &req, http::uresp resp) -> void {
        resp->text("OK").unwrap();
    }).unwrap();

    wait_ctx(ctx);
}

#endif

MANAPICORE_TESTS_MAIN