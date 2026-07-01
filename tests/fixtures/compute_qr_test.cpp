#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <cstdlib>
#include <limits>

#include "include/arithmetic.h"

class ComputeQrTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(ComputeQrTest);
    CPPUNIT_TEST(test_no_carry);
    CPPUNIT_TEST(test_carry);
    CPPUNIT_TEST(test_propagate_only);
    CPPUNIT_TEST(test_multiple_elements);
    CPPUNIT_TEST(test_parallel_matches_serial);
    CPPUNIT_TEST(test_parallel_matches_serial_uneven_chunks);
    CPPUNIT_TEST(test_parallel_matches_serial_more_threads_than_chunks);
    CPPUNIT_TEST_SUITE_END();

  public:
    void test_no_carry()
    {
        const uint8_t x[] = {1};
        const uint8_t y[] = {2};
        uint8_t out[1];

        arithmetic::compute_qr(out, x, y, 1);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0), out[0]);
    }

    void test_carry()
    {
        const uint8_t max = std::numeric_limits<uint8_t>::max();
        const uint8_t x[] = {max};
        const uint8_t y[] = {1};
        uint8_t out[1];

        arithmetic::compute_qr(out, x, y, 1);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(1), out[0]);
    }

    void test_propagate_only()
    {
        const uint8_t max = std::numeric_limits<uint8_t>::max();
        const uint8_t x[] = {static_cast<uint8_t>(max - 1)};
        const uint8_t y[] = {1};
        uint8_t out[1];

        arithmetic::compute_qr(out, x, y, 1);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(2), out[0]);
    }

    void test_multiple_elements()
    {
        const uint8_t max = std::numeric_limits<uint8_t>::max();
        const uint8_t x[] = {1, max, static_cast<uint8_t>(max - 1)};
        const uint8_t y[] = {2, 1, 1};
        uint8_t out[3];

        arithmetic::compute_qr(out, x, y, 3);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0), out[0]);
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(1), out[1]);
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(2), out[2]);
    }

    void test_parallel_matches_serial()
    {
        const int n = 100;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected[n];
        uint8_t actual[n];

        arithmetic::compute_qr(expected, x, y, n);
        arithmetic::compute_qr_parallel(actual, x, y, n, 4, 7);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_parallel_matches_serial_uneven_chunks()
    {
        const int n = 53;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected[n];
        uint8_t actual[n];

        arithmetic::compute_qr(expected, x, y, n);
        arithmetic::compute_qr_parallel(actual, x, y, n, 3, 4);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }

    void test_parallel_matches_serial_more_threads_than_chunks()
    {
        const int n = 10;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected[n];
        uint8_t actual[n];

        arithmetic::compute_qr(expected, x, y, n);
        arithmetic::compute_qr_parallel(actual, x, y, n, 16, 1);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(ComputeQrTest);
