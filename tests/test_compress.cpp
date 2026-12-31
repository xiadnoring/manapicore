#include <vector>

#include <manapicore/log/ManapiInitTools.hpp>
#include <manapicore/rt/ManapiProcess.hpp>
#include <manapicore/io/ManapiFetch2.hpp>
#include <manapicore/text/ManapiString.hpp>
#include <manapicore/json/ManapiJson.hpp>
#include <manapicore/rt/ManapiEasyCancelToken.hpp>

#include <manapicore/num/ManapiMath.hpp>
#include <manapicore/crypto/ManapiCryptoUtils.hpp>
#include <manapicore/mem/ManapiSlice.hpp>
#include <manapicore/compress/ManapiCompress.hpp>

#include "./utest.h"
#include "./tools.hpp"

#define MANAPI__COMPRESS_TEXT "Hello World!\n\nMy name is Timur.\nI am 19 years old"

#if MANAPICORE_ZLIB_DEPENDENCY

UTEST(compress, compress_deflate) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(manapi::allocator::area_size()).unwrap();
            manapi::text::random(bt.data(), bt.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        {
            manapi::compress::deflate_compress dc (9);
            ri = dc.compress(z, false).unwrap();
            ri.push_back(dc.compress( manapi::slice () , true).unwrap());
        }

        {
            manapi::compress::deflate_decompress dd;
            ro = dd.decompress(ri, false).unwrap();
            ro.push_back(dd.decompress(manapi::slice (), true).unwrap());
        }

        ASSERT_TRUE(z.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(compress, compress_gzip) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(manapi::allocator::area_size()).unwrap();
            manapi::text::random(bt.data(), bt.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        {
            manapi::compress::gzip_compress dc (9);
            ri = dc.compress(z, true).unwrap();
        }

        {
            manapi::compress::gzip_decompress dd;
            ro = dd.decompress(ri, true).unwrap();
        }

        ASSERT_TRUE(z.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(compress, compress_gzip_small_data) {
    auto ctx = init_ctx(utest_result);
    {
        assert(sizeof (MANAPI__COMPRESS_TEXT) == 50);
        auto st = std::string (MANAPI__COMPRESS_TEXT);
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(4096).unwrap();
            ::memcpy (bt.data(), st.data(), st.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        auto gg = z.subslice(0, 49).unwrap();

        {
            manapi::compress::gzip_compress dc (9);
            ri = dc.compress(gg, false).unwrap();
            ri.push_back(dc.compress( z.subslice(0, 0).unwrap() , true).unwrap());
        }

        {
            manapi::compress::gzip_decompress dd;
            ro = dd.decompress(ri, true).unwrap();
        }

        ASSERT_TRUE(gg.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

#endif

#if MANAPICORE_ZSTD_DEPENDENCY

UTEST(compress, compress_zstd) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(manapi::allocator::area_size()).unwrap();
            manapi::text::random(bt.data(), bt.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        {
            manapi::compress::zstd_compress dc (1, 0);
            ri = dc.compress(z, false).unwrap();
            ri.push_back(dc.compress( manapi::slice () , true).unwrap());
        }

        {
            manapi::compress::zstd_decompress dd;
            ro = dd.decompress(ri, false).unwrap();
            ro.push_back(dd.decompress(manapi::slice (), true).unwrap());
        }

        ASSERT_TRUE(z.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(compress, compress_zstd_small_data) {
    auto ctx = init_ctx(utest_result);
    {
        assert(sizeof (MANAPI__COMPRESS_TEXT) == 50);
        auto st = std::string (MANAPI__COMPRESS_TEXT);
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(4096).unwrap();
            ::memcpy (bt.data(), st.data(), st.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        auto gg = z.subslice(0, 49).unwrap();

        {
            manapi::compress::zstd_compress dc (1, 0);
            ri = dc.compress(gg, false).unwrap();
            ri.push_back(dc.compress( z.subslice(0, 0).unwrap() , true).unwrap());
        }

        {
            manapi::compress::zstd_decompress dd;
            ro = dd.decompress(ri, true).unwrap();
        }

        ASSERT_TRUE(gg.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

#endif

#if MANAPICORE_BROTLI_DEPENDENCY

UTEST(compress, compress_brotli) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(manapi::allocator::area_size()).unwrap();
            manapi::text::random(bt.data(), bt.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        {
            manapi::compress::brotli_compress dc (11, 22, 0);
            ri = dc.compress(z, false).unwrap();
            ri.push_back(dc.compress( manapi::slice () , true).unwrap());
        }

        {
            manapi::compress::brotli_decompress dd;
            ro = dd.decompress(ri, false).unwrap();
            ro.push_back(dd.decompress(manapi::slice (), true).unwrap());
        }

        ASSERT_TRUE(z.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(compress, compress_brotli_small_data) {
    auto ctx = init_ctx(utest_result);
    {
        assert(sizeof (MANAPI__COMPRESS_TEXT) == 50);
        auto st = std::string (MANAPI__COMPRESS_TEXT);
        manapi::slice z;
        for (int i = 0; i < 2; i++) {
            auto bt = manapi::rt::allocator()->buffer(4096).unwrap();
            ::memcpy (bt.data(), st.data(), st.size());

            z.push_back(std::move(bt));
        }

        manapi::slice ri;
        manapi::slice ro;

        auto gg = z.subslice(0, 49).unwrap();

        {
            manapi::compress::brotli_compress dc (11, 22, 0);
            ri = dc.compress(gg, false).unwrap();
            ri.push_back(dc.compress( z.subslice(0, 0).unwrap() , true).unwrap());
        }

        {
            manapi::compress::brotli_decompress dd;
            ro = dd.decompress(ri, true).unwrap();
        }

        ASSERT_TRUE(gg.cmp(ro) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

#endif

MANAPICORE_TESTS_MAIN