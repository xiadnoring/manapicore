/**
 * @file ManapiMath.hpp
 * @brief Provides math utilities
 *
 * @author Timur Zajnullin
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <manapicore/ManapiUtils.hpp>

/**
 * Namespace with math utilities
 */
namespace manapi::num {
    /**
     * Binary Pow Utility
     *
     * @param a the integer
     * @param n the power
     * @return a raised to the power of n
     */
    int64_t binpow(int64_t a, int n) MANAPICORE_NOEXCEPT;

    /**
     * Get a random integer between nmin and nmax, inclusive
     *
     * @param nmin minimum limit
     * @param nmax maximum limit
     * @return the randomly generated integer
     */
    size_t random (size_t nmin, size_t nmax) MANAPICORE_NOEXCEPT;

    /**
     * Get a random integer between nmin and nmax, inclusive
     *
     * @param nmin minimum limit
     * @param nmax maximum limit
     * @return the randomly generated integer
     */
    uint64_t random64 (uint64_t nmin, uint64_t nmax) MANAPICORE_NOEXCEPT;

    /**
     * Get a random integer between nmin and nmax, inclusive
     *
     * @param nmin minimum limit
     * @param nmax maximum limit
     * @return the randomly generated integer
     */
    uint32_t random32 (uint32_t nmin, uint32_t nmax) MANAPICORE_NOEXCEPT;

    /**
     * Get a FAST random integer between nmin and nmax, inclusive.
     *
     * NOT cryptographically secure: thread_local xorshift64* state,
     * seeded once per thread. No syscalls, no re-seeding per call.
     * Do NOT use for keys, tokens, or anything security-sensitive.
     *
     * @param nmin minimum limit
     * @param nmax maximum limit
     * @return the randomly generated integer
     */
    uint64_t fast_random64 (uint64_t nmin, uint64_t nmax) MANAPICORE_NOEXCEPT;

    /**
     * Get a FAST random integer between nmin and nmax, inclusive.
     * @see fast_random64
     */
    uint32_t fast_random32 (uint32_t nmin, uint32_t nmax) MANAPICORE_NOEXCEPT;

    /**
     * Get a FAST random integer between nmin and nmax, inclusive.
     * @see fast_random64
     */
    std::size_t fast_random (std::size_t nmin, std::size_t nmax) MANAPICORE_NOEXCEPT;
}