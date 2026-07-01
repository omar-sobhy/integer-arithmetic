#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <functional>

#include "include/arithmetic.h"

class PrefixScanTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(PrefixScanTest);
    CPPUNIT_TEST(test_matches_serial_single_chunk);
    CPPUNIT_TEST(test_matches_serial_multiple_chunks);
    CPPUNIT_TEST(test_uneven_final_chunk);
    CPPUNIT_TEST(test_more_threads_than_chunks);
    CPPUNIT_TEST(test_single_thread);
    CPPUNIT_TEST(test_custom_operator);
    CPPUNIT_TEST_SUITE_END();

  public:
    void test_matches_serial_single_chunk()
    {
        const int n = 8;
        const int in[] = {1, 2, 3, 4, 5, 6, 7, 8};
        int expected[n];
        int actual[n];

        arithmetic::prefix_scan(expected, in, n, std::plus<int>());
        arithmetic::prefix_scan_parallel(actual, in, n, std::plus<int>(), 4, 64);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_matches_serial_multiple_chunks()
    {
        const int n = 100;
        int in[n];
        for (int i = 0; i < n; ++i)
        {
            in[i] = i + 1;
        }

        int expected[n];
        int actual[n];

        arithmetic::prefix_scan(expected, in, n, std::plus<int>());
        arithmetic::prefix_scan_parallel(actual, in, n, std::plus<int>(), 4, 7);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_uneven_final_chunk()
    {
        const int n = 10;
        int in[n];
        for (int i = 0; i < n; ++i)
        {
            in[i] = i + 1;
        }

        int expected[n];
        int actual[n];

        arithmetic::prefix_scan(expected, in, n, std::plus<int>());
        arithmetic::prefix_scan_parallel(actual, in, n, std::plus<int>(), 3, 4);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_more_threads_than_chunks()
    {
        const int n = 10;
        int in[n];
        for (int i = 0; i < n; ++i)
        {
            in[i] = i + 1;
        }

        int expected[n];
        int actual[n];

        arithmetic::prefix_scan(expected, in, n, std::plus<int>());
        arithmetic::prefix_scan_parallel(actual, in, n, std::plus<int>(), 16, 4);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_single_thread()
    {
        const int n = 20;
        int in[n];
        for (int i = 0; i < n; ++i)
        {
            in[i] = i + 1;
        }

        int expected[n];
        int actual[n];

        arithmetic::prefix_scan(expected, in, n, std::plus<int>());
        arithmetic::prefix_scan_parallel(actual, in, n, std::plus<int>(), 1, 3);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_custom_operator()
    {
        const int n = 15;
        int in[n];
        for (int i = 0; i < n; ++i)
        {
            in[i] = (i % 5) + 1;
        }

        auto max_op = [](int a, int b) { return a > b ? a : b; };

        int expected[n];
        int actual[n];

        arithmetic::prefix_scan(expected, in, n, max_op);
        arithmetic::prefix_scan_parallel(actual, in, n, max_op, 4, 4);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(PrefixScanTest);
