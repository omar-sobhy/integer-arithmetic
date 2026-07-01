#ifndef PREFIX_SCAN_H
#define PREFIX_SCAN_H

#include <algorithm>
#include <cstdint>
#include <vector>

#include <tbb/blocked_range.h>
#include <tbb/parallel_for.h>
#include <tbb/task_arena.h>

namespace arithmetic
{
template <typename T, typename F> void prefix_scan(T *out, const T *in, int n, F op)
{
    out[0] = in[0];
    for (int i = 1; i < n; ++i)
    {
        out[i] = op(out[i - 1], in[i]);
    }
}

template <typename T, typename Gen, typename F>
void prefix_scan_parallel_generated_in_arena(T *out, int n, Gen gen, F op, int block_size)
{
    if (n <= 0)
    {
        return;
    }

    block_size = std::max(1, block_size);

    const int num_chunks = (n + block_size - 1) / block_size;

    auto chunk_start = [&](int c) { return c * block_size; };

    auto chunk_end = [&](int c) { return std::min(n, chunk_start(c) + block_size); };

    // Phase 1: scan each chunk independently, as if it were its own array.
    tbb::parallel_for(tbb::blocked_range<int>(0, num_chunks),
                      [&](const tbb::blocked_range<int> &range)
                      {
                          for (int c = range.begin(); c < range.end(); ++c)
                          {
                              int start = chunk_start(c);
                              int end = chunk_end(c);

                              out[start] = gen(start);
                              for (int i = start + 1; i < end; ++i)
                              {
                                  out[i] = op(out[i - 1], gen(i));
                              }
                          }
                      });

    if (num_chunks <= 1)
    {
        return;
    }

    // Phase 2: fold chunk totals into running offsets, one per chunk.
    std::vector<T> offsets(num_chunks - 1);
    offsets[0] = out[chunk_end(0) - 1];
    for (int c = 1; c < num_chunks - 1; ++c)
    {
        offsets[c] = op(offsets[c - 1], out[chunk_end(c) - 1]);
    }

    // Phase 3: apply the preceding offset to every element of a chunk.
    tbb::parallel_for(tbb::blocked_range<int>(1, num_chunks),
                      [&](const tbb::blocked_range<int> &range)
                      {
                          for (int c = range.begin(); c < range.end(); ++c)
                          {
                              int start = chunk_start(c);
                              int end = chunk_end(c);
                              const T &offset = offsets[c - 1];

                              for (int i = start; i < end; ++i)
                              {
                                  out[i] = op(offset, out[i]);
                              }
                          }
                      });
}

template <typename T, typename F>
void prefix_scan_parallel_in_arena(T *out, const T *in, int n, F op, int block_size)
{
    prefix_scan_parallel_generated_in_arena(out, n, [&](int i) { return in[i]; }, op, block_size);
}

template <typename T, typename F>
void prefix_scan_parallel(T *out, const T *in, int n, F op, int num_threads, int block_size)
{
    num_threads = std::max(1, num_threads);

    tbb::task_arena arena(num_threads);
    arena.execute([&] { prefix_scan_parallel_in_arena(out, in, n, op, block_size); });
}
} // namespace arithmetic

#endif
