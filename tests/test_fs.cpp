#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiProcess.hpp>
#include <manapicore/json/ManapiJson.hpp>
#include <manapicore/json/ManapiJsonMask.hpp>
#include <manapicore/json/ManapiJsonBuilder.hpp>
#include <manapicore/io/ManapiFilesystem.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>

#include "./utest.h"
#include "./tools.hpp"

UTEST(fs_path, basename_1) {
    std::string path = manapi::io::fs::path::join ("hello", "test", "no");
    ASSERT_TRUE(manapi::io::fs::path::basename(path) == "no");
}

UTEST(fs_path, basename_2) {
    std::string path = manapi::io::fs::path::join ("hello", "..", "test", "..", "no.ext");
    ASSERT_TRUE(manapi::io::fs::path::basename(path) == "no.ext");
}

UTEST(fs_path, basename_3) {
    std::string path = "hello";
    ASSERT_TRUE(manapi::io::fs::path::basename(path) == "hello");
    path = "hello.ext";
    ASSERT_TRUE(manapi::io::fs::path::basename(path) == "hello.ext");
}

UTEST(fs_path, basename_4) {
    std::string path = manapi::io::fs::path::join ("hello", "test", ".no");
    ASSERT_TRUE(manapi::io::fs::path::basename(path) == ".no");
}

UTEST(fs_path, join_1) {
    std::string path = manapi::io::fs::path::join ("hello", "test", "no");
    std::string s{"hello"};
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("test");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("no");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, join_2) {
    std::string path = manapi::io::fs::path::join ("hello", ".", "test", "..", ".", "no");
    std::string s{"hello"};
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("no");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, join_3) {
    std::string path = manapi::io::fs::path::join ("hello", ".",".",".",".",".",".",".", "test", "..","test", "..","..","hello","test", "..", ".", "no");
    std::string s{"hello"};
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("no");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, join_4) {
#ifdef _WIN32
    std::string path = manapi::io::fs::path::join (".\\hello", ".", "test", "..", ".", "no");
#else
    std::string path = manapi::io::fs::path::join ("./hello", ".", "test", "..", ".", "no");
#endif
    std::string s = manapi::io::fs::path::current_path();
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("hello");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("no");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, join_5) {
    std::string path1 = manapi::io::fs::path::join(".", "..", "hello");
    std::string path2 = manapi::io::fs::path::join("..", "hello");
    ASSERT_TRUE (path1 == path2);
}

UTEST(fs_path, join_6) {
    std::string b = manapi::io::fs::path::root_directory();
    std::string path = manapi::io::fs::path::join (b, "hello", "test", "no");
    std::string s = b;
    s += std::string_view{"hello"};
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("test");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("no");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, join_7) {
    std::string b = manapi::io::fs::path::root_directory();
    std::string path = manapi::io::fs::path::join ("A", "B", "C", "..", "..", "..", "..", "..", "..", ".", "A");
    ASSERT_TRUE (path == "A");
}

UTEST(fs_path, join_8) {
    std::string b = manapi::io::fs::path::root_directory();
    std::string path = manapi::io::fs::path::join ("A", "B", "C", "D");
    ASSERT_TRUE (manapi::text::count(manapi::io::fs::path::delimiter, path) == 3);
}

UTEST(fs_path, serialize_1) {
#ifdef _WIN32
    std::string path = manapi::io::fs::path::serialize("\\\\\\\\\\dev\\\\.\\.\\.\\shm\\\\shm\\..\\..\\..\\dev\\\\shm\\\\.\\.\\\\dev\\shm\\..\\..");
#else
    std::string path = manapi::io::fs::path::serialize("/////dev//./././shm//shm/../../../dev//shm//././/dev/shm/../..");
#endif
    std::string s = "";
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("dev");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("shm");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, serialize_2) {
#ifdef _WIN32
    std::string path = manapi::io::fs::path::serialize(".\\\\\\\\\\dev\\\\.\\.\\.\\shm\\\\shm\\..\\..\\..\\dev\\\\shm\\\\.\\.\\\\dev\\shm\\..\\..");
#else
    std::string path = manapi::io::fs::path::serialize("./////dev//./././shm//shm/../../../dev//shm//././/dev/shm/../..");
#endif
    std::string s = manapi::io::fs::path::current_path();
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("dev");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("shm");
    ASSERT_TRUE (path == (s));
}


UTEST(fs_path, serialize_3) {
#ifdef _WIN32
    std::string path = manapi::io::fs::path::serialize("hello\\next");
#else
    std::string path = manapi::io::fs::path::serialize("hello/next");
#endif
    std::string s = {};
    s.append("hello");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("next");
    ASSERT_TRUE (path == (s));
}

UTEST(fs_path, serialize_4) {
#ifdef _WIN32
    std::string path = manapi::io::fs::path::serialize("\\hello\\next");
#else
    std::string path = manapi::io::fs::path::serialize("/hello/next");
#endif
    std::string s = {};
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("hello");
    s.append(manapi::io::fs::path::string_delimiter);
    s.append("next");
    ASSERT_TRUE (path == (s));
}

UTEST(fs, read_and_write_1) {
    auto ctx = init_ctx(utest_result);

    manapi::rt::run ([&] () -> manapi::future<> {
        char test[100000];
        auto const path = manapi::io::fs::path::join(".", "data-test-read_and_write_1.txt");
        for (int i = 0; i < 100000; i++) {
            test[i] = (char)(i % 10);
        }
        auto exists_res = co_await manapi::io::fs::exists(path);
        if (exists_res.ok() && exists_res.unwrap()) {
            auto remove_res = co_await manapi::io::fs::unlink(path);
            remove_res.unwrap();
        }
        auto write_res = co_await manapi::io::fs::write (path, std::string (test, sizeof (test)), manapi::ev::IRWXU, manapi::ev::FS_O_CREAT|manapi::ev::FS_O_TRUNC|manapi::ev::FS_O_WRONLY);
        
#define return co_return
        ASSERT_TRUE_MSG (write_res.ok(), "check write result");
        auto read_res = co_await manapi::io::fs::read (path, manapi::ev::FS_O_RDONLY);
        ASSERT_TRUE_MSG (read_res.ok(), "check read result");
        auto result = read_res.unwrap();
        ASSERT_TRUE_MSG (result.size() == sizeof (test) && !memcmp (result.data(), test, sizeof (test)), "check fs read/write result");
#undef return

        co_await ctx->stop();
    });

    wait_ctx(ctx);
}
UTEST(fs, mkdir_1) {
    auto ctx = init_ctx(utest_result);

    manapi::rt::run ([&] () -> manapi::future<> {
        manapi::unwrap(co_await manapi::io::fs::mkdir(manapi::io::fs::path::join(".", "mkdir-1", "mkdir-1-1", "mkdir-1-1-1"), 0755, true));
#define return co_return
        ASSERT_TRUE_MSG (manapi::unwrap(co_await manapi::io::fs::exists(
            manapi::io::fs::path::join("mkdir-1", "mkdir-1-1", "mkdir-1-1-1"))), "check mkdir-1-1-1 existence");
#undef return

        std::filesystem::remove_all("mkdir-1");

        co_await ctx->stop();
    });

    wait_ctx(ctx);
}
UTEST(fs, rm_dir_all_1) {
    auto ctx = init_ctx(utest_result);

    manapi::rt::run ([&] () -> manapi::future<> {
        co_await manapi::io::fs::mkdir("rmdir-test-1");
        co_await manapi::io::fs::mkdir(manapi::io::fs::path::join("rmdir-test-1", "hello"));
        co_await manapi::io::fs::write(manapi::io::fs::path::join("rmdir-test-1", "hello", "test.txt"), "hello world", 0755);
        co_await manapi::io::fs::write(manapi::io::fs::path::join("rmdir-test-1", "test.txt"), "hello world", 0755);

        manapi::unwrap(co_await manapi::io::fs::rmdir_all("rmdir-test-1"));

#define return co_return
        ASSERT_TRUE_MSG (!manapi::unwrap(co_await manapi::io::fs::exists("rmdir-test-1")), "check rmdir-test-1 existence");
#undef return

        co_await ctx->stop();
    });

    wait_ctx(ctx);
}
UTEST(fs, rm_dir_all_2) {
    auto ctx = init_ctx(utest_result);

    manapi::rt::run ([&] () -> manapi::future<> {
        co_await manapi::io::fs::mkdir("rmdir-test-2-nodelete");
        co_await manapi::io::fs::mkdir("rmdir-test-2");
        co_await manapi::io::fs::mkdir(manapi::io::fs::path::join("rmdir-test-2-nodelete", "nodelete.please"));
        co_await manapi::io::fs::mkdir(manapi::io::fs::path::join("rmdir-test-2", "hello"));
        co_await manapi::io::fs::write(manapi::io::fs::path::join("rmdir-test-2", "hello", "test.txt"), "hello world", 0755);
        co_await manapi::io::fs::write(manapi::io::fs::path::join("rmdir-test-2", "test.txt"), "hello world", 0755);
        co_await manapi::io::fs::symlink("../rmdir-test-2-nodelete", manapi::io::fs::path::join("rmdir-test-2", "shared.lnk"), UV_FS_SYMLINK_DIR);

        manapi::unwrap(co_await manapi::io::fs::rmdir_all("rmdir-test-2"));

#define return co_return
        ASSERT_TRUE_MSG (!manapi::unwrap(co_await manapi::io::fs::exists("rmdir-test-2")), "check rmdir-test-2 existence");
        ASSERT_TRUE_MSG (manapi::unwrap(co_await manapi::io::fs::exists("rmdir-test-2-nodelete")), "check rmdir-test-2-nodelete existence");
#undef return

        manapi::unwrap(co_await manapi::io::fs::rmdir_all("rmdir-test-2-nodelete"));

        co_await ctx->stop();
    });

    wait_ctx(ctx);
}

MANAPICORE_TESTS_MAIN