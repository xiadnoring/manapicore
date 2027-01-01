#include <random>
#include <atomic>
#include <ctime>
#include <cstdlib>
#ifndef _WIN32
#   include <unistd.h>
#   define manapi__getpid() (::getpid())
#else
#   include <process.h>
#   define manapi__getpid() (::_getpid())
#endif
#if defined(__linux__)
#   include <sys/random.h>
#   if defined(GRND_NONBLOCK)
#       define MANAPICORE_HAS_GETRANDOM
#   endif
#endif

#include <manapicore/num/ManapiMath.hpp>
#include "../detail/ManapiUtils.hpp"

static unsigned manapi__rand_unsigned() MANAPICORE_NOEXCEPT {
#if defined(_WIN32)
    return static_cast<unsigned>(std::rand());
#else
    return static_cast<unsigned>(::random());
#endif
}

static void manapi__srand_unsigned(unsigned int s) MANAPICORE_NOEXCEPT {
#if defined(_WIN32)
    std::srand(s);
#else
    ::srandom(s);
#endif
}

int64_t manapi::num::binpow(int64_t a, int n) MANAPICORE_NOEXCEPT {
    if (n < 0) {
        return 0;   // OVERFLOW-001 fixed: negative exponent would loop forever
    }
    int64_t res = 1;
    while (n != 0) {
        if (n & 1)
            res = res * a;
        a = a * a;
        n >>= 1;
    }

    return res;
}

/* a 64-bit seed for a thread-local PRNG engine: getrandom() when available
 * (one syscall per thread), otherwise libc PRNG + time/pid/ASLR.
 * std::random_device is not used: it is expensive (it opens /dev/urandom
 * or runs rdrand on every construction) */
static uint64_t manapi__seed64 () MANAPICORE_NOEXCEPT {
    uint64_t seed = 0;
#ifdef MANAPICORE_HAS_GETRANDOM
    std::size_t done = 0;
    while (done < sizeof (seed)) {
        auto const r = ::getrandom(reinterpret_cast<char *> (&seed) + done, sizeof (seed) - done, 0);
        if (r > 0) {
            done += static_cast<std::size_t> (r);
            continue;
        }
        if (r < 0 && errno == EINTR) {
            continue;
        }
        break;
    }
    if (done == sizeof (seed)) {
        return seed;
    }
#endif
    static std::atomic<bool> seeded{false};
    bool expected = false;
    if (seeded.compare_exchange_strong(expected, true)) {
        ::manapi__srand_unsigned(static_cast<unsigned> (::time (nullptr))
            ^ static_cast<unsigned> (manapi__getpid ()));
    }

    seed = (static_cast<uint64_t> (::manapi__rand_unsigned ()) << 32)
        | static_cast<uint64_t> (::manapi__rand_unsigned ());
    /* ASLR: the stack address differs between threads and runs */
    seed ^= reinterpret_cast<uint64_t> (&seed);
    /* splitmix64 scramble so a weak seed never yields zero state */
    seed ^= seed >> 30; seed *= 0xbf58476d1ce4e5b9ULL;
    seed ^= seed >> 27; seed *= 0x94d049bb133111ebULL;
    seed ^= seed >> 31;
    return seed | 1;
}

size_t manapi::num::random(size_t nmin, size_t nmax) MANAPICORE_NOEXCEPT {
    if constexpr (sizeof (size_t) == sizeof (uint64_t)) {
        return manapi::num::random64(static_cast<uint64_t>(nmin), static_cast<uint64_t>(nmax));
    }
    else {
        return manapi::num::random32(static_cast<uint32_t>(nmin), static_cast<uint32_t>(nmax));
    }
}

uint64_t manapi::num::random64 (uint64_t nmin, uint64_t nmax) MANAPICORE_NOEXCEPT {
    /* the engine is created once per thread: no random_device, no mt19937
     * setup on every call */
    static thread_local std::mt19937_64 random_ng (manapi__seed64());
    std::uniform_int_distribution<std::mt19937_64::result_type > dist (nmin, nmax);

    return dist (random_ng);
}

uint32_t manapi::num::random32 (uint32_t nmin, uint32_t nmax) MANAPICORE_NOEXCEPT {
    static thread_local std::mt19937 random_ng (static_cast<std::mt19937::result_type> (manapi__seed64()));
    std::uniform_int_distribution<std::mt19937::result_type > dist (nmin, nmax);

    return static_cast<uint32_t>(dist (random_ng));
}

/* fast, insecure per-thread PRNG (xorshift64*) */
static uint64_t manapi__fast_random_state () MANAPICORE_NOEXCEPT {
    thread_local uint64_t state = [] () -> uint64_t {
        /* seed from libc PRNG + time/pid/ASLR: std::random_device is
         * expensive (it opens /dev/urandom or runs rdrand on every
         * construction) and this PRNG is explicitly insecure anyway */
        static std::atomic<bool> seeded{false};
        bool expected = false;
        if (seeded.compare_exchange_strong(expected, true)) {
            ::manapi__srand_unsigned(static_cast<unsigned> (::time (nullptr))
                ^ static_cast<unsigned> (manapi__getpid ()));
        }

        uint64_t seed = (static_cast<uint64_t> (::manapi__rand_unsigned ()) << 32)
            | static_cast<uint64_t> (::manapi__rand_unsigned ());
        /* ASLR: the stack address differs between threads and runs */
        seed ^= reinterpret_cast<uint64_t> (&seed);
        /* splitmix64 scramble so a weak seed never yields zero state */
        seed ^= seed >> 30; seed *= 0xbf58476d1ce4e5b9ULL;
        seed ^= seed >> 27; seed *= 0x94d049bb133111ebULL;
        seed ^= seed >> 31;
        return seed | 1;
    } ();
    return state;
}

static uint64_t manapi__fast_random_next () MANAPICORE_NOEXCEPT {
    thread_local uint64_t state = manapi__fast_random_state();
    uint64_t x = state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

static uint64_t manapi__fast_random_range (uint64_t nmin, uint64_t nmax) MANAPICORE_NOEXCEPT {
    if (nmax <= nmin)
        return nmin;
    const uint64_t range = nmax - nmin + 1;
    /* rejection sampling: no modulo bias */
    const uint64_t limit = UINT64_MAX - UINT64_MAX % range;
    uint64_t v;
    do {
        v = manapi__fast_random_next();
    } while (v >= limit);
    return nmin + v % range;
}

uint64_t manapi::num::fast_random64 (uint64_t nmin, uint64_t nmax) MANAPICORE_NOEXCEPT {
    return manapi__fast_random_range(nmin, nmax);
}

uint32_t manapi::num::fast_random32 (uint32_t nmin, uint32_t nmax) MANAPICORE_NOEXCEPT {
    return static_cast<uint32_t> (manapi__fast_random_range(nmin, nmax));
}

std::size_t manapi::num::fast_random (std::size_t nmin, std::size_t nmax) MANAPICORE_NOEXCEPT {
    if constexpr (sizeof (std::size_t) == sizeof (uint64_t)) {
        return static_cast<std::size_t> (manapi__fast_random_range(nmin, nmax));
    }
    else {
        return static_cast<std::size_t> (manapi::num::fast_random32(
            static_cast<uint32_t>(nmin), static_cast<uint32_t>(nmax)));
    }
}

