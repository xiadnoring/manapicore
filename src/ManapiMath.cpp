#include <random>

#include <manapicore/num/ManapiMath.hpp>
#include "detail/ManapiUtils.hpp"

int64_t manapi::num::binpow(int64_t a, int n) MANAPICORE_NOEXCEPT {
    int64_t res = 1;
    while (n != 0) {
        if (n & 1)
            res = res * a;
        a = a * a;
        n >>= 1;
    }

    return res;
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
    std::random_device random_dev;
    std::mt19937_64 random_ng (random_dev());
    std::uniform_int_distribution<std::mt19937_64::result_type > dist (nmin, nmax);

    return dist (random_ng);
}

uint32_t manapi::num::random32 (uint32_t nmin, uint32_t nmax) MANAPICORE_NOEXCEPT {
    std::random_device random_dev;
    std::mt19937 random_ng (random_dev());
    std::uniform_int_distribution<std::mt19937::result_type > dist (nmin, nmax);

    return static_cast<uint32_t>(dist (random_ng));
}

/* fast, insecure per-thread PRNG (xorshift64*) */
static uint64_t manapi__fast_random_state () MANAPICORE_NOEXCEPT {
    thread_local uint64_t state = [] () -> uint64_t {
        std::random_device dev;
        uint64_t seed = (static_cast<uint64_t> (dev()) << 32) | dev();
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

