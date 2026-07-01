#ifndef UTIL_H
#define UTIL_H

#include <cstdint>
#include <gmpxx.h>

namespace arithmetic
{
template <typename T> T *generate_random(int n, T limit)
{
    T *out = new T[n];

    for (int i = 0; i < n; ++i)
    {
        out[i] = static_cast<T>(rand() % limit);
    }

    return out;
}

template <typename T> mpz_class to_mpz(const T *limbs, int n)
{
    mpz_class result;
    mpz_import(result.get_mpz_t(), n, -1, sizeof(T), 0, 0, limbs);
    return result;
}
} // namespace arithmetic

#endif