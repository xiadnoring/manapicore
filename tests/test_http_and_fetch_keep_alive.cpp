#include "ManapiInitTools.hpp"
#include "ManapiProcess.hpp"
#include "ManapiFetch2.hpp"
#include "ManapiString.hpp"
#include "ManapiHttp.hpp"
#include "json/ManapiJson.hpp"
#include "std/ManapiEasyCancelToken.hpp"

#include "./utest.h"
#include "./tools.hpp"


#if defined(MANAPICORE_FETCH_SUPPORT) && false

UTEST (http_and_fetch, keep_alive_1) {
    using http = manapi::io::http::server;

//    manapi::init_tools::log_trace_init( manapi::debug::LOG_TRACE_HARD );
//    manapi::init_tools::log_name_enable( "all", true );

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

            auto fetch_res = co_await manapi::io::fetch2::http_client("http://127.0.0.1:" HTTP1PORT "/keep_alive", std::move(jparams));

            manapi_log_trace2 ("manapicore::http_client", "fetch2:response finish#3");
            auto http_client = fetch_res.unwrap();
            manapi_log_trace2 ("manapicore::http_client", "fetch2:response finish#4");
#define return co_return
            ASSERT_TRUE_MSG((http_client->ok()), "check response status");
#undef return
            manapi_log_trace2 ("manapicore::http_client", "fetch2:response finish#5");

            auto text_res = co_await http_client->text();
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