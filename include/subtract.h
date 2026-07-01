#ifndef SUBTRACT_H
#define SUBTRACT_H

#include <algorithm>
#include <cstdint>

#include "prefix_scan.h"

#include <tbb/blocked_range.h>
#include <tbb/parallel_for.h>
#include <tbb/task_arena.h>

namespace arithmetic
{
template <typename T> inline T compute_eg_single(T x_i, T y_i)
{
    T e = x_i == y_i ? 1 : 0;
    T g = 1 - e - (x_i > y_i ? 1 : 0);

    return e << 1 | g;
}

template <typename T> void compute_eg(T *out, const T *x, const T *y, int n)
{
    for (int i = 0; i < n; ++i)
    {
        out[i] = compute_eg_single(x[i], y[i]);
    }
}

template <typename T>
void compute_eg_parallel_in_arena(T *out, const T *x, const T *y, int n, int block_size)
{
    if (n <= 0)
    {
        return;
    }

    block_size = std::max(1, block_size);

    tbb::parallel_for(
        tbb::blocked_range<int>(0, n, block_size),
        [&](const tbb::blocked_range<int> &r)
        { compute_eg(out + r.begin(), x + r.begin(), y + r.begin(), static_cast<int>(r.size())); });
}

template <typename T>
void compute_eg_parallel(T *out, const T *x, const T *y, int n, int num_threads, int block_size)
{
    num_threads = std::max(1, num_threads);

    tbb::task_arena arena(num_threads);
    arena.execute([&] { compute_eg_parallel_in_arena(out, x, y, n, block_size); });
}

template <typename T> T combine_eg(T earlier, T later)
{
    T e1 = earlier >> 1;
    T g1 = earlier & 1;
    T e2 = later >> 1;
    T g2 = later & 1;

    T e = e1 * e2;
    T g = e2 * g1 + g2;

    return static_cast<T>(e << 1 | g);
}

template <typename T> T sub_serial(T *out, const T *x, const T *y, int n)
{
    T borrow = 0;

    for (int i = 0; i < n; ++i)
    {
        T diff = x[i] - y[i];
        T borrow_from_sub = x[i] < y[i] ? 1 : 0;

        out[i] = diff - borrow;
        T borrow_from_borrow = out[i] > diff ? 1 : 0;

        borrow = borrow_from_sub | borrow_from_borrow;
    }

    return borrow;
}

template <typename T>
T sub_parallel(T *out, const T *x, const T *y, int n, int num_threads, int block_size, T *scanned)
{
    num_threads = std::max(1, num_threads);

    tbb::task_arena arena(num_threads);
    arena.execute(
        [&]
        {
            prefix_scan_parallel_generated_in_arena(
                scanned,
                n,
                [&](int i) { return compute_eg_single(x[i], y[i]); },
                combine_eg<T>,
                block_size);

            tbb::parallel_for(tbb::blocked_range<int>(0, n, block_size),
                              [&](const tbb::blocked_range<int> &r)
                              {
                                  for (int i = r.begin(); i < r.end(); ++i)
                                  {
                                      T borrow_in = i == 0 ? T(0) : (scanned[i - 1] & 1);
                                      out[i] = x[i] - y[i] - borrow_in;
                                  }
                              });
        });

    return scanned[n - 1] & 1;
}

template <typename T>
T sub_parallel(T *out, const T *x, const T *y, int n, int num_threads, int block_size)
{
    T *scanned = new T[n];

    T borrow_out = sub_parallel(out, x, y, n, num_threads, block_size, scanned);

    delete[] scanned;

    return borrow_out;
}
} // namespace arithmetic

#endif
