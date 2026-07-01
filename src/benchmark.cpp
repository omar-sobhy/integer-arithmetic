#include <algorithm>
#include <chrono>
#include <cstdint>
#include <execution>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <thread>
#include <vector>

#include "include/arithmetic.h"

namespace
{
const int repeats = 3;

template <typename F> double time_ms(F &&fn)
{
    double best = std::numeric_limits<double>::max();

    for (int rep = 0; rep < repeats; ++rep)
    {
        auto start = std::chrono::steady_clock::now();
        fn();
        auto end = std::chrono::steady_clock::now();

        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();
        best = std::min(best, elapsed);
    }

    return best;
}

template <typename T>
void run_sub_comparison_for_type(const char *type_name, const std::vector<int> &sizes)
{
    unsigned num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0)
    {
        num_threads = 4;
    }

    std::cout << "\n=== " << type_name << " sub limbs (" << sizeof(T) * 8 << "-bit), "
              << num_threads << " threads ===\n";
    std::cout << std::left << std::setw(12) << "limbs" << std::right << std::setw(14)
              << "serial (ms)" << std::setw(16) << "parallel (ms)" << std::setw(20)
              << "parallel+alloc (ms)" << std::setw(12) << "gmp (ms)" << "\n";

    for (int n : sizes)
    {
        const T max = std::numeric_limits<T>::max();

        T *x = arithmetic::generate_random(n, max);
        T *y = arithmetic::generate_random(n, max);
        T *out = new T[n];
        T *scanned = new T[n];

        const int block_size = std::max(1, n / static_cast<int>(num_threads));

        double serial_ms = time_ms([&]() { arithmetic::sub_serial(out, x, y, n); });

        double parallel_ms = time_ms(
            [&]()
            {
                arithmetic::sub_parallel(
                    out, x, y, n, static_cast<int>(num_threads), block_size, scanned);
            });

        double parallel_alloc_ms = time_ms(
            [&]()
            { arithmetic::sub_parallel(out, x, y, n, static_cast<int>(num_threads), block_size); });

        mpz_class a = arithmetic::to_mpz(x, n);
        mpz_class b = arithmetic::to_mpz(y, n);

        double gmp_ms = time_ms(
            [&]()
            {
                mpz_class sum = a - b;
                (void)sum;
            });

        std::cout << std::left << std::setw(12) << n << std::right << std::fixed
                  << std::setprecision(3) << std::setw(14) << serial_ms << std::setw(16)
                  << parallel_ms << std::setw(20) << parallel_alloc_ms << std::setw(12) << gmp_ms
                  << "\n";

        delete[] x;
        delete[] y;
        delete[] out;
        delete[] scanned;
    }
}

template <typename T>
void run_add_comparison_for_type(const char *type_name, const std::vector<int> &sizes)
{
    unsigned num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0)
    {
        num_threads = 4;
    }

    std::cout << "\n=== " << type_name << " add limbs (" << sizeof(T) * 8 << "-bit), "
              << num_threads << " threads ===\n";
    std::cout << std::left << std::setw(12) << "limbs" << std::right << std::setw(14)
              << "serial (ms)" << std::setw(16) << "parallel (ms)" << std::setw(20)
              << "parallel+alloc (ms)" << std::setw(12) << "gmp (ms)" << "\n";

    for (int n : sizes)
    {
        const T max = std::numeric_limits<T>::max();

        T *x = arithmetic::generate_random(n, max);
        T *y = arithmetic::generate_random(n, max);
        T *out = new T[n];
        T *scanned = new T[n];

        const int block_size = std::max(1, n / static_cast<int>(num_threads));

        double serial_ms = time_ms([&]() { arithmetic::add_serial(out, x, y, n); });

        double parallel_ms = time_ms(
            [&]()
            {
                arithmetic::add_parallel(
                    out, x, y, n, static_cast<int>(num_threads), block_size, scanned);
            });

        double parallel_alloc_ms = time_ms(
            [&]()
            { arithmetic::add_parallel(out, x, y, n, static_cast<int>(num_threads), block_size); });

        mpz_class a = arithmetic::to_mpz(x, n);
        mpz_class b = arithmetic::to_mpz(y, n);

        double gmp_ms = time_ms(
            [&]()
            {
                mpz_class sum = a + b;
                (void)sum;
            });

        std::cout << std::left << std::setw(12) << n << std::right << std::fixed
                  << std::setprecision(3) << std::setw(14) << serial_ms << std::setw(16)
                  << parallel_ms << std::setw(20) << parallel_alloc_ms << std::setw(12) << gmp_ms
                  << "\n";

        delete[] x;
        delete[] y;
        delete[] out;
        delete[] scanned;
    }
}

template <typename T>
void run_scan_comparison_for_type(const char *type_name, const std::vector<int> &sizes)
{
    unsigned num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0)
    {
        num_threads = 4;
    }

    std::cout << "\n=== " << type_name << " scan (" << sizeof(T) * 8 << "-bit), " << num_threads
              << " threads ===\n";
    std::cout << std::left << std::setw(12) << "limbs" << std::right << std::setw(16)
              << "ours serial" << std::setw(18) << "ours parallel" << std::setw(16)
              << "std::par (ms)" << "\n";

    for (int n : sizes)
    {
        const T max = std::numeric_limits<T>::max();

        T *x = arithmetic::generate_random(n, max);
        T *y = arithmetic::generate_random(n, max);
        T *matrices = new T[n];
        arithmetic::compute_qr(matrices, x, y, n);

        T *out = new T[n];

        const int block_size = std::max(1, n / static_cast<int>(num_threads));

        double serial_ms = time_ms(
            [&]() { arithmetic::prefix_scan(out, matrices, n, arithmetic::combine_qr<T>); });

        double parallel_ms = time_ms(
            [&]()
            {
                arithmetic::prefix_scan_parallel(out,
                                                 matrices,
                                                 n,
                                                 arithmetic::combine_qr<T>,
                                                 static_cast<int>(num_threads),
                                                 block_size);
            });

        double std_par_ms = time_ms(
            [&]()
            {
                std::inclusive_scan(
                    std::execution::par, matrices, matrices + n, out, arithmetic::combine_qr<T>);
            });

        std::cout << std::left << std::setw(12) << n << std::right << std::fixed
                  << std::setprecision(3) << std::setw(16) << serial_ms << std::setw(18)
                  << parallel_ms << std::setw(16) << std_par_ms << "\n";

        delete[] x;
        delete[] y;
        delete[] matrices;
        delete[] out;
    }
}
} // namespace

int main()
{
    const std::vector<int> sizes = {1000, 10000, 100000, 1000000, 10000000, 100000000};

    run_add_comparison_for_type<uint8_t>("uint8_t", sizes);
    run_add_comparison_for_type<uint32_t>("uint32_t", sizes);
    run_add_comparison_for_type<uint64_t>("uint64_t", sizes);

    run_sub_comparison_for_type<uint8_t>("uint8_t", sizes);
    run_sub_comparison_for_type<uint32_t>("uint32_t", sizes);
    run_sub_comparison_for_type<uint64_t>("uint64_t", sizes);

    run_scan_comparison_for_type<uint8_t>("uint8_t", sizes);
    run_scan_comparison_for_type<uint32_t>("uint32_t", sizes);
    run_scan_comparison_for_type<uint64_t>("uint64_t", sizes);

    return 0;
}
