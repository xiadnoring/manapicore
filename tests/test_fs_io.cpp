//
// Created by Timur on 11/28/25.
//

#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiProcess.hpp>
#include <manapicore/json/ManapiJson.hpp>
#include <manapicore/json/ManapiJsonMask.hpp>
#include <manapicore/json/ManapiJsonBuilder.hpp>
#include <manapicore/io/ManapiFilesystem.hpp>
#include <manapicore/io/ManapiFileStream.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>

#include "./utest.h"
#include "./tools.hpp"

UTEST(fs, unique_file) {
    auto ctx = init_ctx(utest_result);

    manapi::rt::run ([&] () -> manapi::future<> {
        auto z = manapi::unwrap(co_await manapi::io::fs::open("create_test.tmp", manapi::ev::FS_O_CREAT|manapi::ev::FS_O_RDWR, 0755));

        auto handle = z.get();
#define return co_return
        ASSERT_TRUE(handle == z.release().unwrap());
#undef return
        z.reset (handle);

        z.reset();
        manapi::unwrap(co_await manapi::io::fs::unlink("create_test.tmp"));

        co_await ctx->stop();
    });

    wait_ctx(ctx);
}

MANAPICORE_TESTS_MAIN