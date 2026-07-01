#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <cstdlib>

#include "include/arithmetic.h"

class AddTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(AddTest);
    CPPUNIT_TEST(test_to_mpz_single_limb);
    CPPUNIT_TEST(test_to_mpz_little_endian);
    CPPUNIT_TEST(test_add_serial_matches_gmp);
    CPPUNIT_TEST(test_add_parallel_matches_gmp);
    CPPUNIT_TEST(test_add_parallel_scratch_buffer_overload_matches_gmp);
    CPPUNIT_TEST(test_add_serial_and_parallel_agree);
    CPPUNIT_TEST_SUITE_END();

  public:
    void test_to_mpz_single_limb()
    {
        const uint8_t limbs[] = {42};
        CPPUNIT_ASSERT_EQUAL(mpz_class(42), arithmetic::to_mpz(limbs, 1));
    }

    // limbs[0] is the least significant limb.
    void test_to_mpz_little_endian()
    {
        const uint8_t limbs[] = {0x01, 0x02};
        CPPUNIT_ASSERT_EQUAL(mpz_class(0x0201), arithmetic::to_mpz(limbs, 2));
    }

    void test_add_serial_matches_gmp()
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
        uint8_t carry = arithmetic::add_serial(out, x, y, n);

        mpz_class expected = arithmetic::to_mpz(x, n) + arithmetic::to_mpz(y, n);
        mpz_class actual = arithmetic::to_mpz(out, n) + (mpz_class(carry) << (n * 8));

        CPPUNIT_ASSERT_EQUAL(expected, actual);
    }

    void test_add_parallel_matches_gmp()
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
        uint8_t carry = arithmetic::add_parallel(out, x, y, n, 4, 8);

        mpz_class expected = arithmetic::to_mpz(x, n) + arithmetic::to_mpz(y, n);
        mpz_class actual = arithmetic::to_mpz(out, n) + (mpz_class(carry) << (n * 8));

        CPPUNIT_ASSERT_EQUAL(expected, actual);
    }

    void test_add_parallel_scratch_buffer_overload_matches_gmp()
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
        uint8_t carry = arithmetic::add_parallel(out, x, y, n, 4, 8, matrices, scanned);

        mpz_class expected = arithmetic::to_mpz(x, n) + arithmetic::to_mpz(y, n);
        mpz_class actual = arithmetic::to_mpz(out, n) + (mpz_class(carry) << (n * 8));

        CPPUNIT_ASSERT_EQUAL(expected, actual);
    }

    void test_add_serial_and_parallel_agree()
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
        uint8_t serial_carry = arithmetic::add_serial(serial_out, x, y, n);
        uint8_t parallel_carry = arithmetic::add_parallel(parallel_out, x, y, n, 8, 16);

        CPPUNIT_ASSERT_EQUAL(serial_carry, parallel_carry);
        for (int i = 0; i < n; ++i)
        {
            CPPUNIT_ASSERT_EQUAL(serial_out[i], parallel_out[i]);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(AddTest);
