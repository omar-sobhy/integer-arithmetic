#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <cstdlib>

#include "include/arithmetic.h"

class CombineQrTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(CombineQrTest);
    CPPUNIT_TEST(test_no_carry_either_side);
    CPPUNIT_TEST(test_earlier_generates_later_absorbs);
    CPPUNIT_TEST(test_earlier_propagates_later_generates);
    CPPUNIT_TEST(test_both_propagate);
    CPPUNIT_TEST(test_both_generate);
    CPPUNIT_TEST(test_associative);
    CPPUNIT_TEST(test_scan_recovers_ripple_carry);
    CPPUNIT_TEST(test_scan_parallel_recovers_ripple_carry);
    CPPUNIT_TEST_SUITE_END();

  public:
    // (q=0, r=0): carry_out = 0 regardless of carry_in. Combined with
    // anything after it, the result should still never produce a carry.
    void test_no_carry_either_side()
    {
        const uint8_t none = 0b00;

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b00), arithmetic::combine_qr(none, none));
    }

    // Earlier digit unconditionally generates (q=0, r=1); later digit never
    // passes anything through and never generates on its own (q=0, r=0).
    // Later's carry_in is always 1, but later.q=0 blocks it, so the
    // composed matrix should never carry: q=0, r=0.
    void test_earlier_generates_later_absorbs()
    {
        const uint8_t generate = 0b01;
        const uint8_t blocks = 0b00;

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b00), arithmetic::combine_qr(generate, blocks));
    }

    // Earlier only propagates (q=1, r=0); later unconditionally generates
    // (q=0, r=1). Since later generates regardless of its carry_in, the
    // composed result should unconditionally generate too: q=0, r=1.
    void test_earlier_propagates_later_generates()
    {
        const uint8_t propagate = 0b10;
        const uint8_t generate = 0b01;

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b01),
                             arithmetic::combine_qr(propagate, generate));
    }

    // Both only propagate: composed should only propagate (q=1, r=0).
    void test_both_propagate()
    {
        const uint8_t propagate = 0b10;

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b10),
                             arithmetic::combine_qr(propagate, propagate));
    }

    // Both unconditionally generate: composed should unconditionally
    // generate too (q=0, r=1), not overflow past a single bit even though
    // this uses plain arithmetic +/* rather than bitwise AND/OR.
    void test_both_generate()
    {
        const uint8_t generate = 0b01;

        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b01),
                             arithmetic::combine_qr(generate, generate));
    }

    // 0b11 (q=1, r=1) is unreachable from compute_qr and from composing
    // reachable matrices (r == 1 always forces q == 0), so associativity
    // only needs to hold over the 3 legitimate states: 0b00, 0b01, 0b10.
    void test_associative()
    {
        const uint8_t states[] = {0b00, 0b01, 0b10};

        for (uint8_t a : states)
        {
            for (uint8_t b : states)
            {
                for (uint8_t c : states)
                {
                    uint8_t left = arithmetic::combine_qr(arithmetic::combine_qr(a, b), c);
                    uint8_t right = arithmetic::combine_qr(a, arithmetic::combine_qr(b, c));

                    CPPUNIT_ASSERT_EQUAL(left, right);
                }
            }
        }
    }

    // The per-digit (q, r) matrices from compute_qr, folded left-to-right
    // with combine_qr via prefix_scan, should reproduce the same carry-out
    // bits as a manual ripple-carry addition (starting from carry_in = 0).
    void test_scan_recovers_ripple_carry()
    {
        const int n = 50;
        uint8_t x[n];
        uint8_t y[n];
        
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected_carry[n];
        uint16_t carry = 0;
        for (int i = 0; i < n; ++i)
        {
            uint16_t sum = static_cast<uint16_t>(x[i]) + static_cast<uint16_t>(y[i]) + carry;
            carry = sum >= 256 ? 1 : 0;
            expected_carry[i] = static_cast<uint8_t>(carry);
        }

        uint8_t digit_matrices[n];
        arithmetic::compute_qr(digit_matrices, x, y, n);

        uint8_t scanned[n];
        arithmetic::prefix_scan(scanned, digit_matrices, n, arithmetic::combine_qr<uint8_t>);

        for (int i = 0; i < n; ++i)
        {
            uint8_t actual_carry = scanned[i] & 1;
            CPPUNIT_ASSERT_EQUAL(expected_carry[i], actual_carry);
        }
    }

    void test_scan_parallel_recovers_ripple_carry()
    {
        const int n = 97;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected_carry[n];
        uint16_t carry = 0;
        for (int i = 0; i < n; ++i)
        {
            uint16_t sum = static_cast<uint16_t>(x[i]) + static_cast<uint16_t>(y[i]) + carry;
            carry = sum >= 256 ? 1 : 0;
            expected_carry[i] = static_cast<uint8_t>(carry);
        }

        uint8_t digit_matrices[n];
        arithmetic::compute_qr(digit_matrices, x, y, n);

        uint8_t scanned[n];
        arithmetic::prefix_scan_parallel(
            scanned, digit_matrices, n, arithmetic::combine_qr<uint8_t>, 4, 8);

        for (int i = 0; i < n; ++i)
        {
            uint8_t actual_carry = scanned[i] & 1;
            CPPUNIT_ASSERT_EQUAL(expected_carry[i], actual_carry);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(CombineQrTest);
