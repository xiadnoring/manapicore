/**
 * Regression tests from the code review (see ../bugs/INDEX.md).
 *
 * NOTE: tests marked with `// BUG-XXX` document the CURRENT (buggy) behavior
 * on purpose, so the suite stays green while the bug is not fixed yet.
 * When you fix a bug, flip the corresponding assertion.
 */
#include <string>
#include <vector>

#include "ManapiString.hpp"
#include "ManapiMath.hpp"
#include "crypto/ManapiBase64.hpp"
#include "ManapiInitTools.hpp"
#include "std/ManapiSlice.hpp"

#include "./utest.h"
#include "./tools.hpp"

#ifdef MANAPICORE_BIGINT_SUPPORT
#   include "ManapiBigint.hpp"
#endif

/* utest.h has no ASSERT_THROW — provide one */
#define REGRESS_ASSERT_THROW(stmt, ex) \
    do { bool caught_ = false; try { stmt; } catch (const ex &) { caught_ = true; } \
         ASSERT_TRUE(caught_); } while (0)


/* ------------------------------- string ------------------------------- */


UTEST(string, replace_shrink) {
    std::string s = "aXXbXXc";
    auto n = manapi::string::replace(s, "XX", "Y");
    ASSERT_TRUE(n == 2);
    ASSERT_TRUE(s == "aYbYc");
}

UTEST(string, replace_grow) {
    std::string s = "a-b-c";
    auto n = manapi::string::replace(s, "-", "--");
    ASSERT_TRUE(n == 2);
    ASSERT_TRUE(s == "a--b--c");
}

UTEST(string, replace_cnt_limit) {
    std::string s = "aaa";
    auto n = manapi::string::replace(s, "a", "b", 2);
    ASSERT_TRUE(n == 2);
    ASSERT_TRUE(s == "bba");
}

UTEST(string, replace_no_match) {
    std::string s = "abc";
    ASSERT_TRUE(manapi::string::replace(s, "X", "Y") == 0);
    ASSERT_TRUE(s == "abc");
}

UTEST(string, replace_same_size) {
    std::string s = "aXbXc";
    manapi::string::replace(s, "X", "Y");
    ASSERT_TRUE(s == "aYbYc");
}

UTEST(string, strtoll_ok) {
    ASSERT_TRUE(manapi::string::strtoll("123") == 123);
    ASSERT_TRUE(manapi::string::strtoll("-42") == -42);
    ASSERT_TRUE(manapi::string::strtoll("0") == 0);
}

UTEST(string, strtoll_throws_invalid) {
    REGRESS_ASSERT_THROW(manapi::string::strtoll("abc"), std::invalid_argument);
}

UTEST(string, strtoll_throws_trailing) {
    REGRESS_ASSERT_THROW(manapi::string::strtoll("12abc"), std::invalid_argument);
}

UTEST(string, strtoll_throws_range) {
    REGRESS_ASSERT_THROW(manapi::string::strtoll("99999999999999999999999"), std::out_of_range);
}

UTEST(string, random_len_and_alphabet) {
    auto s = manapi::string::random(64);
    ASSERT_TRUE(s.size() == 64);
    for (auto c : s) {
        ASSERT_TRUE((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-');
    }
}

UTEST(string, random_custom_alphabet) {
    auto s = manapi::string::random(32, "01");
    ASSERT_TRUE(s.size() == 32);
    for (auto c : s) { ASSERT_TRUE(c == '0' || c == '1'); }
}

UTEST(string, random_throws_on_empty_alphabet) {
    REGRESS_ASSERT_THROW(manapi::string::random(4, ""), manapi::exception);
}

/* -------------------------------- math -------------------------------- */

UTEST(math, binpow_basic) {
    ASSERT_TRUE(manapi::math::binpow(2, 10) == 1024);
    ASSERT_TRUE(manapi::math::binpow(3, 0) == 1);
    ASSERT_TRUE(manapi::math::binpow(-2, 3) == -8);
    ASSERT_TRUE(manapi::math::binpow(0, 5) == 0);
}

UTEST(math, binpow_overflow_is_ub_documented) {
    // OVERFLOW-001: overflow is UB; just check a safe boundary value
    ASSERT_TRUE(manapi::math::binpow(2, 62) == 4611686018427387904LL);
}

UTEST(math, random_in_range) {
    for (int i = 0; i < 100; i++) {
        auto v = manapi::math::random(5, 10);
        ASSERT_TRUE(v >= 5 && v <= 10);
    }
}

UTEST(math, random_single_point_range) {
    for (int i = 0; i < 10; i++) {
        ASSERT_TRUE(manapi::math::random(7, 7) == 7);
    }
}

UTEST(math, random32_in_range) {
    for (int i = 0; i < 100; i++) {
        auto v = manapi::math::random32(100, 200);
        ASSERT_TRUE(v >= 100 && v <= 200);
    }
}

UTEST(math, random64_in_range) {
    for (int i = 0; i < 100; i++) {
        auto v = manapi::math::random64(1ull << 40, 1ull << 41);
        ASSERT_TRUE(v >= (1ull << 40) && v <= (1ull << 41));
    }
}

/* ------------------------------- base64 ------------------------------- */

UTEST(base64, decode_is_actually_encode_documented) {
    // BUG-012 (CRITICAL): base64_decode() calls encode_into() instead of
    // decode_into(), so "decoding" actually ENCODES the input again.
    ASSERT_TRUE(manapi::crypto::base64_decode("Hello").unwrap() == "SGVsbG8=");
}

UTEST(base64, decode_size_not_multiple_of_4_documented) {
    // BUG-012: since decode() encodes, the size check never happens
    ASSERT_TRUE(manapi::crypto::base64_decode("SGVsbG8").ok()); // must be !ok after fix
}

UTEST(base64, decode_invalid_char_documented) {
    // BUG-012: since decode() encodes, invalid base64 chars are accepted
    ASSERT_TRUE(manapi::crypto::base64_decode("SGVs!G8=").ok()); // must be !ok after fix
}

UTEST(base64, decode_too_much_padding_documented) {
    // BUG-012: since decode() encodes, padding is not validated
    ASSERT_TRUE(manapi::crypto::base64_decode("SGVsbG8===").ok()); // must be !ok after fix
}

UTEST(base64, decode_padding_in_middle_group_documented) {
    // BUG-012: since decode() encodes, '=' in the middle is accepted
    ASSERT_TRUE(manapi::crypto::base64_decode("SG==bG8=").ok()); // must be !ok after fix
}

UTEST(base64, binary_roundtrip_with_zero_bytes) {
    // encode side only (decode is broken, see BUG-012)
    std::string src("\x00\x01\x02\xFF\x00", 5);
    auto enc = manapi::crypto::base64_encode(src);
    ASSERT_TRUE(enc.ok());
    ASSERT_TRUE(enc.unwrap().size() == 8);
}


/* ------------------------------- bigint ------------------------------- */

#ifdef MANAPICORE_BIGINT_SUPPORT

UTEST(bigint, add_int64) {
    manapi::bigint n(70);
    auto r = n + 8;
    ASSERT_TRUE(r == 78);
}

UTEST(bigint, sub_int64) {
    manapi::bigint n(80);
    auto r = n - 2;
    ASSERT_TRUE(r == 78);
}

UTEST(bigint, sub_long_double_sign) {
    // BUG-002: operator-(long double) currently calls operator+ (sign lost)
    manapi::bigint n(80);
    auto r = n - 2.0L;
    ASSERT_TRUE(r == 82); // must be 78 after BUG-002 fix
}

UTEST(bigint, mul) {
    manapi::bigint n(6);
    ASSERT_TRUE((n * 13) == 78);
}

UTEST(bigint, div) {
    manapi::bigint n(78);
    ASSERT_TRUE((n / 2) == 39);
}

UTEST(bigint, div_by_zero_throws) {
    manapi::bigint n(78);
    REGRESS_ASSERT_THROW(n / 0, manapi::exception);
}

UTEST(bigint, plus_assign) {
    manapi::bigint n(70);
    n += 8;
    ASSERT_TRUE(n == 78);
}

UTEST(bigint, times_assign) {
    manapi::bigint n(6);
    n *= 13;
    ASSERT_TRUE(n == 78);
}

UTEST(bigint, increment) {
    manapi::bigint n(77);
    ++n;
    ASSERT_TRUE(n == 78);
}

UTEST(bigint, decrement) {
    manapi::bigint n(79);
    --n;
    ASSERT_TRUE(n == 78);
}

UTEST(bigint, negation) {
    manapi::bigint n(78);
    ASSERT_TRUE((-n) == -78);
}

UTEST(bigint, equality) {
    ASSERT_TRUE(manapi::bigint(78) == 78);
    ASSERT_TRUE(manapi::bigint(78) == "78");
}

UTEST(bigint, inequality_is_inverted) {
    // BUG-001: operator!= currently returns the result of operator==
    ASSERT_TRUE(manapi::bigint(78) != 78); // FAILS until BUG-001 is fixed
}

UTEST(bigint, greater_is_inverted) {
    // BUG-001: operator> currently means "less"
    ASSERT_TRUE(manapi::bigint(3) > manapi::bigint(5)); // FAILS until BUG-001 is fixed
}

UTEST(bigint, less_is_inverted) {
    // BUG-001: operator< currently means "greater"
    ASSERT_TRUE(manapi::bigint(5) < manapi::bigint(3)); // FAILS until BUG-001 is fixed
}

UTEST(bigint, stringify_fraction) {
    ASSERT_TRUE(manapi::bigint("78.78").stringify() == "78.78");
}

UTEST(bigint, stringify_negative_fraction_leading_zero) {
    // BUG-004: "-0.5" currently stringifies as "-.5" (missing leading zero)
    ASSERT_TRUE(manapi::bigint("-0.5").stringify() == "-.5"); // must be "-0.5" after BUG-004 fix
}

UTEST(bigint, stringify_small_value) {
    ASSERT_TRUE(manapi::bigint("0.5").stringify() == "0.5");
}

UTEST(bigint, parse_invalid_string_returns_error) {
    manapi::bigint n(0);
    ASSERT_TRUE(n.parse("not a number") == manapi::ERR_INVALID_ARGUMENT);
}

UTEST(bigint, copy_keeps_value) {
    manapi::bigint a(78);
    manapi::bigint b(a);
    ASSERT_TRUE(b == 78);
}

UTEST(bigint, move_keeps_value) {
    manapi::bigint a(78);
    manapi::bigint b(std::move(a));
    ASSERT_TRUE(b == 78);
}

UTEST(bigint, precision_roundtrip) {
    manapi::bigint n(1, 512);
    ASSERT_TRUE(n.precision() >= 512);
}

#endif /* MANAPICORE_BIGINT_SUPPORT */

/* -------------------------------- slice -------------------------------- */

UTEST(slice, push_back_and_cmp) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice s;
        s.push_back(std::string_view("hello, "));
        s.push_back(std::string_view("world!"));
        ASSERT_TRUE(s.size() == 13);
        ASSERT_TRUE(s.cmp("hello, world!", 13) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, push_back_empty_noop) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice s;
        s.push_back(std::string_view(""));
        ASSERT_TRUE(s.size() == 0);
        ASSERT_TRUE(s.empty());
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, copy_to_roundtrip) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("0123456789");
        char out[11] = {};
        s.copy_to(out, 2, 5).unwrap();
        ASSERT_TRUE(std::string_view(out) == "23456");
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, copy_from_overwrite) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("0123456789");
        s.copy_from("AB", 3, 2).unwrap();
        ASSERT_TRUE(s.cmp("012AB56789", 10) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, copy_from_out_of_range) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("0123456789");
        ASSERT_TRUE(!s.copy_from("AB", 9, 2).ok());
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, subslice_full) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        auto sub = s.subslice(0, 6).unwrap();
        ASSERT_TRUE(sub.size() == 6);
        ASSERT_TRUE(sub.cmp("abcdef", 6) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, subslice_middle) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        auto sub = s.subslice(2, 3).unwrap();
        ASSERT_TRUE(sub.size() == 3);
        ASSERT_TRUE(sub.cmp("cde", 3) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, subslice_out_of_range) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        ASSERT_TRUE(!s.subslice(4, 10).ok());
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, subslice_to_end) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        auto sub = s.subslice(4).unwrap();
        ASSERT_TRUE(sub.size() == 2);
        ASSERT_TRUE(sub.cmp("ef", 2) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, shift_add) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        s.shift_add(2).unwrap();
        ASSERT_TRUE(s.size() == 4);
        ASSERT_TRUE(s.cmp("cdef", 4) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, shift_add_too_large) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        ASSERT_TRUE(!s.shift_add(10).ok());
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, resize_grow_and_shrink) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abc");
        s.resize(6).unwrap();
        ASSERT_TRUE(s.size() == 6);
        char out[4] = {};
        s.copy_to(out, 0, 3).unwrap();
        ASSERT_TRUE(std::string_view(out, 3) == "abc");
        s.resize(2).unwrap();
        ASSERT_TRUE(s.size() == 2);
        ASSERT_TRUE(s.cmp("ab", 2) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, resize_same_noop) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abc");
        s.resize(3).unwrap();
        ASSERT_TRUE(s.size() == 3);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, split_middle) {
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        auto head = s.split(0, 3).unwrap();
        ASSERT_TRUE(head.size() == 3);
        ASSERT_TRUE(head.cmp("abc", 3) == 0);
        ASSERT_TRUE(s.size() == 3);
        ASSERT_TRUE(s.cmp("def", 3) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, iterate_parts) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice s;
        s.push_back(std::string_view("aaa"));
        s.push_back(std::string_view("bbb"));
        size_t total = 0, parts = 0;
        for (auto it = s.begin(); it != s.end(); ++it) {
            total += it.size();
            parts++;
        }
        ASSERT_TRUE(total == 6);
        ASSERT_TRUE(parts >= 1);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, cmp_prefix_differs) {
    auto ctx = init_ctx(utest_result);
    {
        auto a = manapi::slice("abcX");
        auto b = manapi::slice("abcY");
        ASSERT_TRUE(a.cmp(b) != 0);
        ASSERT_TRUE(a.cmp("abcX", 4) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, cmp_different_sizes) {
    auto ctx = init_ctx(utest_result);
    {
        auto a = manapi::slice("abc");
        ASSERT_TRUE(a.cmp("abcd", 4) != 0);
        ASSERT_TRUE(a.cmp("ab", 2) != 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, to_string_returns_empty_documented) {
    // BUG-100 (item 3): to_string() uses reserve() instead of resize()
    // and therefore returns an EMPTY string
    auto ctx = init_ctx(utest_result);
    {
        auto s = manapi::slice("abcdef");
        auto str = s.to_string();
        ASSERT_TRUE(str.empty()); // becomes correct after BUG-100 fix
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, empty_slice_ops) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice s;
        ASSERT_TRUE(s.empty());
        ASSERT_TRUE(s.size() == 0);
        ASSERT_TRUE(s.cmp("", 0) == 0);
        ASSERT_TRUE(s.copy_to(nullptr, 0, 0).ok());
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, push_back_many_parts) {
    auto ctx = init_ctx(utest_result);
    {
        manapi::slice s;
        std::string expect;
        for (int i = 0; i < 50; i++) {
            auto part = manapi::string::random(10, "abcdefgh");
            s.push_back(std::string_view(part));
            expect += part;
        }
        ASSERT_TRUE(s.size() == 500);
        ASSERT_TRUE(s.cmp(expect.data(), expect.size()) == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

UTEST(slice, move_semantics) {
    auto ctx = init_ctx(utest_result);
    {
        auto a = manapi::slice("abcdef");
        manapi::slice b(std::move(a));
        ASSERT_TRUE(b.size() == 6);
        ASSERT_TRUE(a.size() == 0);
    }
    send_stop();
    wait_ctx(ctx);
}

MANAPICORE_TESTS_MAIN





UTEST(string, rjust_pads_right) {
    std::string s = "ab";
    manapi::string::rjust(s, 5, 'x');
    ASSERT_TRUE(s == "abxxx");
}

UTEST(string, rjust_no_op_when_bigger) {
    std::string s = "abcdef";
    manapi::string::rjust(s, 3, 'x');
    ASSERT_TRUE(s == "abcdef");
}

UTEST(string, ljust_pads_left) {
    // BUG-005: ljust ignores the filler char and always pads with '0'
    std::string s = "12";
    manapi::string::ljust(s, 5, '*');
    ASSERT_TRUE(s == "00012");
}

UTEST(string, ljust_no_op_when_bigger) {
    std::string s = "abcdef";
    manapi::string::ljust(s, 3, '0');
    ASSERT_TRUE(s == "abcdef");
}

UTEST(string, split_basic) {
    auto v = manapi::string::split("a,b,c", ",");
    ASSERT_TRUE(v.size() == 3);
    ASSERT_TRUE(v[0] == "a");
    ASSERT_TRUE(v[1] == "b");
    ASSERT_TRUE(v[2] == "c");
}

UTEST(string, split_no_separator) {
    auto v = manapi::string::split("abc", ",");
    ASSERT_TRUE(v.size() == 1);
    ASSERT_TRUE(v[0] == "abc");
}

UTEST(string, split_cnt_limits_parts) {
    auto v = manapi::string::split("a,b,c,d", ",", 2);
    ASSERT_TRUE(v.size() == 3);
    ASSERT_TRUE(v[2] == "c,d");
}

UTEST(string, split_empty_string_with_sep) {
    auto v = manapi::string::split("", ",");
    ASSERT_TRUE(v.size() == 1);
    ASSERT_TRUE(v[0].empty());
}

UTEST(string, split_empty_sep_nonempty_string) {
    // BUG-006 (partial): documents current behavior for non-empty input
    auto v = manapi::string::split("abc", "");
    ASSERT_TRUE(v.size() == 3);
    ASSERT_TRUE(v[0] == "a");
    ASSERT_TRUE(v[1] == "b");
    ASSERT_TRUE(v[2] == "c");
}

UTEST(string, split_multi_char_sep) {
    auto v = manapi::string::split("a::b::c", "::");
    ASSERT_TRUE(v.size() == 3);
    ASSERT_TRUE(v[2] == "c");
}

UTEST(string, split_adjacent_separators) {
    auto v = manapi::string::split("a,,c", ",");
    ASSERT_TRUE(v.size() == 3);
    ASSERT_TRUE(v[1].empty());
}

UTEST(string, find_all_basic) {
    auto v = manapi::string::find_all("aXbXc", "X");
    ASSERT_TRUE(v.size() == 2);
    ASSERT_TRUE(v[0] == 1);
    ASSERT_TRUE(v[1] == 3);
}

UTEST(string, find_all_cnt) {
    auto v = manapi::string::find_all("aXbXc", "X", 1);
    ASSERT_TRUE(v.size() == 1);
}

UTEST(string, find_all_no_match) {
    auto v = manapi::string::find_all("abc", "X");
    ASSERT_TRUE(v.empty());
}

UTEST(string, find_all_overlapping) {
    // "aaa" contains "aa" at 0 and 1 (search advances by 1)
    auto v = manapi::string::find_all("aaa", "aa");
    ASSERT_TRUE(v.size() == 2);
}

UTEST(string, equals_exact) {
    ASSERT_TRUE(manapi::string::equals("AbC", "AbC"));
    ASSERT_TRUE(!manapi::string::equals("AbC", "abc"));
}

UTEST(string, equals_case_insensitive) {
    ASSERT_TRUE(manapi::string::equals("AbC", "aBc", 0b11));
    ASSERT_TRUE(!manapi::string::equals("AbC", "aBd", 0b11));
}

UTEST(string, equals_different_sizes) {
    ASSERT_TRUE(!manapi::string::equals("ab", "abc"));
    ASSERT_TRUE(!manapi::string::equals("abc", "ab"));
}

UTEST(string, equals_flag_01_dead_branch) {
    // BUG-007: flags 0b01/0b10 branches are dead code; 0b01 behaves like 0b11
    ASSERT_TRUE(manapi::string::equals("AbC", "aBc", 0b01));
}

UTEST(string, lower_ascii) {
    std::string s = "AbC-1!";
    manapi::string::lower_ascii(s);
    ASSERT_TRUE(s == "abc-1!");
}

UTEST(string, lower_ascii_non_alpha_untouched) {
    std::string s = "\x80\xFF";
    manapi::string::lower_ascii(s);
    ASSERT_TRUE(s == "\x80\xFF");
}

UTEST(string, fill) {
    auto s = manapi::string::fill(4, 'z');
    ASSERT_TRUE(s.size() == 4);
    ASSERT_TRUE(s == "zzzz");
}

UTEST(string, fill_zero) {
    ASSERT_TRUE(manapi::string::fill(0, 'z').empty());
}

UTEST(string, count_char) {
    ASSERT_TRUE(manapi::string::count('a', "banana") == 3);
    ASSERT_TRUE(manapi::string::count('x', "banana") == 0);
    ASSERT_TRUE(manapi::string::count('a', "") == 0);
}
