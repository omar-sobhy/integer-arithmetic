#include <cppunit/extensions/HelperMacros.h>

#include <cstdint>
#include <cstdlib>

#include "include/arithmetic.h"

class CombineEgTest : public CppUnit::TestFixture
{
    CPPUNIT_TEST_SUITE(CombineEgTest);
    CPPUNIT_TEST(test_no_borrow_either_side);
    CPPUNIT_TEST(test_earlier_generates_later_absorbs);
    CPPUNIT_TEST(test_earlier_propagates_later_generates);
    CPPUNIT_TEST(test_both_propagate);
    CPPUNIT_TEST(test_both_generate);
    CPPUNIT_TEST(test_associative);
    CPPUNIT_TEST(test_scan_recovers_ripple_borrow);
    CPPUNIT_TEST(test_scan_parallel_recovers_ripple_borrow);
    CPPUNIT_TEST_SUITE_END();

public:
    // (e=0, g=0): borrow_out = 0 regardless of borrow_in. Combined with
    // anything after it, the result should still never borrow.
    void test_no_borrow_either_side()
    {
        const uint8_t none = 0b00;
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b00), arithmetic::combine_eg(none, none));
    }

    // Earlier digit unconditionally generates (e=0, g=1); later digit never
    // borrows regardless of its own borrow_in (e=0, g=0). Later's borrow_in
    // is always 1, but later.e=0 blocks it, so the composed matrix should
    // never borrow: e=0, g=0.
    void test_earlier_generates_later_absorbs()
    {
        const uint8_t generate = 0b01;
        const uint8_t blocks = 0b00;
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b00), arithmetic::combine_eg(generate, blocks));
    }

    // Earlier only propagates (e=1, g=0); later unconditionally generates
    // (e=0, g=1). Since later generates regardless of its borrow_in, the
    // composed result should unconditionally generate too: e=0, g=1.
    void test_earlier_propagates_later_generates()
    {
        const uint8_t propagate = 0b10;
        const uint8_t generate = 0b01;
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b01), arithmetic::combine_eg(propagate, generate));
    }

    // Both only propagate: composed should only propagate (e=1, g=0).
    void test_both_propagate()
    {
        const uint8_t propagate = 0b10;
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b10), arithmetic::combine_eg(propagate, propagate));
    }

    // Both unconditionally generate: composed should unconditionally
    // generate too (e=0, g=1), not overflow past a single bit.
    void test_both_generate()
    {
        const uint8_t generate = 0b01;
        CPPUNIT_ASSERT_EQUAL(static_cast<uint8_t>(0b01), arithmetic::combine_eg(generate, generate));
    }

    // 0b11 (e=1, g=1) is unreachable from compute_eg and from composing
    // reachable matrices (e == 1 always forces g == 0), so associativity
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
                    uint8_t left = arithmetic::combine_eg(arithmetic::combine_eg(a, b), c);
                    uint8_t right = arithmetic::combine_eg(a, arithmetic::combine_eg(b, c));
                    CPPUNIT_ASSERT_EQUAL(left, right);
                }
            }
        }
    }

    // The per-digit (e, g) matrices from compute_eg, folded left-to-right
    // with combine_eg via prefix_scan, should reproduce the same borrow-out
    // bits as a manual ripple-borrow subtraction (starting from borrow_in
    // = 0).
    void test_scan_recovers_ripple_borrow()
    {
        const int n = 50;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected_borrow[n];
        int16_t borrow = 0;
        for (int i = 0; i < n; ++i)
        {
            int16_t diff = static_cast<int16_t>(x[i]) - static_cast<int16_t>(y[i]) - borrow;
            borrow = diff < 0 ? 1 : 0;
            expected_borrow[i] = static_cast<uint8_t>(borrow);
        }

        uint8_t digit_matrices[n];
        arithmetic::compute_eg(digit_matrices, x, y, n);

        uint8_t scanned[n];
        arithmetic::prefix_scan(scanned, digit_matrices, n, arithmetic::combine_eg<uint8_t>);

        for (int i = 0; i < n; ++i)
        {
            uint8_t actual_borrow = scanned[i] & 1;
            CPPUNIT_ASSERT_EQUAL(expected_borrow[i], actual_borrow);
        }
    }

    void test_scan_parallel_recovers_ripple_borrow()
    {
        const int n = 97;
        uint8_t x[n];
        uint8_t y[n];
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<uint8_t>(rand() % 256);
            y[i] = static_cast<uint8_t>(rand() % 256);
        }

        uint8_t expected_borrow[n];
        int16_t borrow = 0;
        for (int i = 0; i < n; ++i)
        {
            int16_t diff = static_cast<int16_t>(x[i]) - static_cast<int16_t>(y[i]) - borrow;
            borrow = diff < 0 ? 1 : 0;
            expected_borrow[i] = static_cast<uint8_t>(borrow);
        }

        uint8_t digit_matrices[n];
        arithmetic::compute_eg(digit_matrices, x, y, n);

        uint8_t scanned[n];
        arithmetic::prefix_scan_parallel(scanned, digit_matrices, n, arithmetic::combine_eg<uint8_t>, 4, 8);

        for (int i = 0; i < n; ++i)
        {
            uint8_t actual_borrow = scanned[i] & 1;
            CPPUNIT_ASSERT_EQUAL(expected_borrow[i], actual_borrow);
        }
    }
};

CPPUNIT_TEST_SUITE_REGISTRATION(CombineEgTest);
