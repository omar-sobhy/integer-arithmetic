#ifndef ADD_H
#define ADD_H

#include <algorithm>
#include <cstdint>
#include <limits>

#include "prefix_scan.h"

#include <tbb/blocked_range.h>
#include <tbb/parallel_for.h>
#include <tbb/task_arena.h>

namespace arithmetic
{
template <typename T> inline T compute_qr_single(T x_i, T y_i)
{
    const T b = std::numeric_limits<T>::max();

    T sum = x_i + y_i;

    T r = sum < x_i || sum < y_i ? 1 : 0;

    T overflows_with_carry = r == 1 || sum == b ? 1 : 0;

    T q = overflows_with_carry - r;

    return q << 1 | r;
}

template <typename T> void compute_qr(T *out, const T *x, const T *y, int n)
{
    for (int i = 0; i < n; ++i)
    {
        out[i] = compute_qr_single(x[i], y[i]);
    }
}

template <typename T>
void compute_qr_parallel_in_arena(T *out, const T *x, const T *y, int n, int block_size)
{
    if (n <= 0)
    {
        return;
    }

    block_size = std::max(1, block_size);

    tbb::parallel_for(
        tbb::blocked_range<int>(0, n, block_size),
        [&](const tbb::blocked_range<int> &r)
        { compute_qr(out + r.begin(), x + r.begin(), y + r.begin(), static_cast<int>(r.size())); });
}

template <typename T>
void compute_qr_parallel(T *out, const T *x, const T *y, int n, int num_threads, int block_size)
{
    num_threads = std::max(1, num_threads);

    tbb::task_arena arena(num_threads);
    arena.execute([&] { compute_qr_parallel_in_arena(out, x, y, n, block_size); });
}

template <typename T> inline T combine_qr(T earlier, T later)
{
    T q1 = earlier >> 1;
    T r1 = earlier & 1;
    T q2 = later >> 1;
    T r2 = later & 1;

    T q = q1 * q2;
    T r = q2 * r1 + r2;

    return static_cast<T>(q << 1 | r);
}

template <typename T> T add_serial(T *out, const T *x, const T *y, int n)
{
    T carry = 0;

    for (int i = 0; i < n; ++i)
    {
        T sum = x[i] + y[i];
        T carry_from_sum = sum < x[i] || sum < y[i] ? 1 : 0;

        out[i] = sum + carry;
        T carry_from_add = out[i] < sum ? 1 : 0;

        carry = carry_from_sum | carry_from_add;
    }

    return carry;
}

template <typename T>
T add_parallel(T *out, const T *x, const T *y, int n, int num_threads, int block_size, T *scanned)
{
    num_threads = std::max(1, num_threads);

    tbb::task_arena arena(num_threads);
    arena.execute(
        [&]
        {
            prefix_scan_parallel_generated_in_arena(
                scanned,
                n,
                [&](int i) { return compute_qr_single(x[i], y[i]); },
                combine_qr<T>,
                block_size);

            tbb::parallel_for(tbb::blocked_range<int>(0, n, block_size),
                              [&](const tbb::blocked_range<int> &r)
                              {
                                  for (int i = r.begin(); i < r.end(); ++i)
                                  {
                                      T carry_in = i == 0 ? T(0) : (scanned[i - 1] & 1);
                                      out[i] = x[i] + y[i] + carry_in;
                                  }
                              });
        });

    return scanned[n - 1] & 1;
}

template <typename T>
T add_parallel(T *out, const T *x, const T *y, int n, int num_threads, int block_size)
{
    T *scanned = new T[n];

    T carry_out = add_parallel(out, x, y, n, num_threads, block_size, scanned);

    delete[] scanned;

    return carry_out;
}
} // namespace arithmetic

#endif
