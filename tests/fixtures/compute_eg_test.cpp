#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <cstdlib>

#include "include/arithmetic.h"

class ComputeEgTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(ComputeEgTest);
    CPPUNIT_TEST(test_equal);
    CPPUNIT_TEST(test_less_than);
    CPPUNIT_TEST(test_greater_than);
    CPPUNIT_TEST(test_multiple_elements);
    CPPUNIT_TEST(test_parallel_matches_serial);
    CPPUNIT_TEST(test_parallel_matches_serial_uneven_chunks);
    CPPUNIT_TEST(test_parallel_matches_serial_more_threads_than_chunks);
    CPPUNIT_TEST_SUITE_END();

  public:
    // x == y: generates (e=1, g=0).
    void test_equal()
    {
        const uint8_t x[] = {5};
        const uint8_t y[] = {5};
        uint8_t out[1];

        arithmetic::compute_eg(out, x, y, 1);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b10), out[0]);
    }

    // x < y: unconditionally borrows (e=0, g=1).
    void test_less_than()
    {
        const uint8_t x[] = {3};
        const uint8_t y[] = {5};
        uint8_t out[1];

        arithmetic::compute_eg(out, x, y, 1);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b01), out[0]);
    }

    // x > y: never borrows (e=0, g=0).
    void test_greater_than()
    {
        const uint8_t x[] = {7};
        const uint8_t y[] = {5};
        uint8_t out[1];

        arithmetic::compute_eg(out, x, y, 1);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b00), out[0]);
    }

    void test_multiple_elements()
    {
        const uint8_t x[] = {5, 3, 7};
        const uint8_t y[] = {5, 5, 5};
        uint8_t out[3];

        arithmetic::compute_eg(out, x, y, 3);

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b10), out[0]);
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b01), out[1]);
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b00), out[2]);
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

        arithmetic::compute_eg(expected, x, y, n);
        arithmetic::compute_eg_parallel(actual, x, y, n, 4, 7);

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

        arithmetic::compute_eg(expected, x, y, n);
        arithmetic::compute_eg_parallel(actual, x, y, n, 3, 4);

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

        arithmetic::compute_eg(expected, x, y, n);
        arithmetic::compute_eg_parallel(actual, x, y, n, 16, 1);

        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(expected[i], actual[i]);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(ComputeEgTest);
