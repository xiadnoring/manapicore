// Пример: fetch2 запрос к https://store.manapi.ru с логированием в консоль.
//
// Сборка (из корня проекта):
//   g++ -std=c++23 -I include -I cmake-build-debug/include \
//     examples/fetch_store.cpp -L cmake-build-debug -lmanapicore \
//     -o /tmp/fetch_store
// Запуск:
//   LD_LIBRARY_PATH=cmake-build-debug /tmp/fetch_store

#include <iostream>
#include <format>
#include <functional>

#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/rt/ManapiEasyCancelToken.hpp>
#include <manapicore/io/ManapiFetch2.hpp>
#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/log/ManapiLogger.hpp>

int main () {
    using namespace manapi;

    // логи manapicore в консоль
    init_tools::enable_log_name("manapicore", true);
    manapi::init_tools::init_log_trace(debug::LOG_TRACE_LOW);

    auto ctx = runtime::create(0).unwrap();

    // колбэк логгера: всё, что пишет библиотека, уходит в stdout ("чат")
    ctx->logger()->callback([] (logger_type type, std::string_view service,
                                int error_code, std::string msg) {
        const char *level = type == LOGGER_ERROR ? "ERROR" : type == LOGGER_WARNING ? "WARN" : "DEBUG";
        if (error_code)
            std::cout << std::format("[{}:{}] {}: {}", service, error_code, level, msg) << "\n";
        else
            std::cout << std::format("[{}] {}: {}", service, level, msg) << "\n";
    });

    return ctx->run(0, [] (std::function<void()> bind) mutable -> void {
        auto log = [] (std::string_view msg) {
            std::cout << std::format("[app] {}", msg) << "\n";
        };

        manapi::rt::run ([log, bind = std::move(bind)] () mutable -> manapi::future<> {
            log ("fetching https://store.manapi.ru/ ...");

            manapi::json params = {
                {"method", "GET"},
                {"verbose", false}
            };

            auto fetch_res = co_await io::fetch2::fetch ("https://store.manapi.ru/",
                                                        std::move(params),
                                                        cancel_tokens::timeout (15000));

            if (!fetch_res) {
                log (std::format ("fetch failed: {}", fetch_res.err().fullmsg()));
                co_await manapi::rt::current()->stop();
                co_return;
            }

            auto response = fetch_res.unwrap();

            log (std::format ("HTTP status: {}", response->status()));

            for (auto const &[name, value]: response->headers()) {
                log (std::format ("header: {}: {}", name, value));
            }

            auto text = co_await response->text();
            if (!text) {
                log ("failed to read the response body");
                co_await manapi::rt::current()->stop();
                co_return;
            }

            auto body = text.unwrap();
            log (std::format ("body: {} bytes", body.size()));
            if (body.size() <= 2048) {
                std::cout << body << "\n";
            }

            log ("done");
            co_await manapi::rt::current()->stop();
        });
    }).code();
}
