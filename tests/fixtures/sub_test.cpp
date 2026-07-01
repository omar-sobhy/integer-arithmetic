#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <cstdlib>

#include "include/arithmetic.h"

class SubTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(SubTest);
    CPPUNIT_TEST(test_sub_serial_matches_gmp);
    CPPUNIT_TEST(test_sub_parallel_matches_gmp);
    CPPUNIT_TEST(test_sub_parallel_scratch_buffer_overload_matches_gmp);
    CPPUNIT_TEST(test_sub_serial_and_parallel_agree);
    CPPUNIT_TEST_SUITE_END();

  public:
    // Checks out[] and borrow against GMP: if x >= y the result is exact
    // and borrow should be 0; if x < y, out[] holds the 2's complement
    // wraparound (true_diff + 2^(n*8)) and borrow should be 1.
    static void assert_matches_gmp(const uint8_t *x, const uint8_t *y, const uint8_t *out, uint8_t borrow, int n)
    {
        mpz_class raw_diff = arithmetic::to_mpz(x, n) - arithmetic::to_mpz(y, n);
        mpz_class modulus = mpz_class(1) << (n * 8);

        mpz_class expected_diff = raw_diff < 0 ? raw_diff + modulus : raw_diff;
        uint8_t expected_borrow = raw_diff < 0 ? 1 : 0;

        CPPUNIT_ASSERT_EQUAL(expected_borrow, borrow);
        CPPUNIT_ASSERT_EQUAL(expected_diff, arithmetic::to_mpz(out, n));
    }

    void test_sub_serial_matches_gmp()
    {
        const int n = 64;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t out[n];
        uint8_t borrow = arithmetic::sub_serial(out, x, y, n);

        assert_matches_gmp(x, y, out, borrow, n);
    }

    void test_sub_parallel_matches_gmp()
    {
        const int n = 173;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t out[n];
        uint8_t borrow = arithmetic::sub_parallel(out, x, y, n, 4, 8);

        assert_matches_gmp(x, y, out, borrow, n);
    }

    void test_sub_parallel_scratch_buffer_overload_matches_gmp()
    {
        const int n = 173;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t out[n];
        uint8_t matrices[n];
        uint8_t scanned[n];
        uint8_t borrow = arithmetic::sub_parallel(out, x, y, n, 4, 8, matrices, scanned);

        assert_matches_gmp(x, y, out, borrow, n);
    }

    void test_sub_serial_and_parallel_agree()
    {
        const int n = 200;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t serial_out[n];
        uint8_t parallel_out[n];
        uint8_t serial_borrow = arithmetic::sub_serial(serial_out, x, y, n);
        uint8_t parallel_borrow = arithmetic::sub_parallel(parallel_out, x, y, n, 8, 16);

        CPPUNIT_ASSERT_EQUAL(serial_borrow, parallel_borrow);
        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(serial_out[i], parallel_out[i]);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(SubTest);
