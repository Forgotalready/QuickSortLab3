#include "sort_test_utils.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <limits>
#include <numeric>
#include <vector>

using namespace test_utils;

TEST(Primitives, EmptyRange) {
    std::vector<int> v;
    sort_vector(v, std::less<int>{});
    EXPECT_TRUE(v.empty());

    int *p = nullptr;
    ::sort(p, p, std::less<int>{});
    SUCCEED();
}

TEST(Primitives, SingleElement) {
    std::vector<int> v{42};
    sort_vector(v, std::less<int>{});
    EXPECT_EQ(v, (std::vector<int>{42}));
}

TEST(Primitives, AscendingPairWithTinyThreshold) {
    for (int thr : {0, 1}) {
        ThresholdGuard guard(thr);
        expect_matches_std_sort(std::vector<int>{1, 2}, std::less<int>{});
        expect_matches_std_sort(std::vector<int>{2, 1}, std::less<int>{});
        expect_matches_std_sort(std::vector<int>{7, 7}, std::less<int>{});
    }
}

TEST(Primitives, SortedReversedAndEqual) {
    std::vector<int> sorted(1000);
    std::iota(sorted.begin(), sorted.end(), 0);
    expect_matches_std_sort(sorted, std::less<int>{});

    auto reversed = sorted;
    std::reverse(reversed.begin(), reversed.end());
    expect_matches_std_sort(reversed, std::less<int>{});

    expect_matches_std_sort(std::vector<int>(1000, 7), std::less<int>{});
    expect_matches_std_sort(random_ints(2000, 1, 6), std::less<int>{});
}

TEST(Primitives, ExtremeIntValues) {
    std::vector<int> v{std::numeric_limits<int>::max(), 0, std::numeric_limits<int>::min(),
                       -1, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()};
    expect_matches_std_sort(v, std::less<int>{});
}

TEST(Primitives, OtherIntegralTypes) {
    expect_matches_std_sort(std::vector<unsigned>{5u, 0u, 4000000000u, 3u, 4000000000u},
                            std::less<unsigned>{});
    expect_matches_std_sort(std::vector<char>{'b', 'a', 'z', 'a', '\0'}, std::less<char>{});
    expect_matches_std_sort(std::vector<long long>{-9000000000LL, 0, 9000000000LL, -1},
                            std::less<long long>{});
}

TEST(Primitives, BoolArray) {
    bool a[] = {true, false, true, true, false, false};
    ::sort(a, a + 6, std::less<bool>{});
    EXPECT_TRUE(std::is_sorted(std::begin(a), std::end(a)));
    EXPECT_EQ(std::count(std::begin(a), std::end(a), true), 3);
}

TEST(Primitives, DoubleValues) {
    std::vector<double> v{0.0, -0.0, 1.5, -2.25, 1e300, -1e300,
                          std::numeric_limits<double>::infinity(),
                          -std::numeric_limits<double>::infinity(),
                          std::numeric_limits<double>::denorm_min()};
    expect_matches_std_sort(v, std::less<double>{});
}

TEST(Primitives, DescendingComparator) {
    expect_matches_std_sort(random_ints(500, -1000, 1000), std::greater<int>{});
}

TEST(Primitives, ComparatorWithTies) {
    auto by_abs = [](int a, int b) { return std::abs(a) < std::abs(b); };
    check_sort(random_ints(300, -50, 50), by_abs, std::less<int>{});
}

TEST(Primitives, ComparatorIsActuallyUsed) {
    int calls = 0;
    auto counting = [&calls](int a, int b) { ++calls; return a < b; };
    auto v = random_ints(100, 0, 1000);
    sort_vector(v, counting);
    expect_sorted(v, std::less<int>{});
    EXPECT_GT(calls, 0);
}

TEST(Primitives, SortsOnlyRequestedSubRange) {
    std::vector<int> v{-100, -200, 5, 4, 3, 2, 1, -300, -400};
    ::sort(v.data() + 2, v.data() + 7, std::less<int>{});
    EXPECT_EQ(v[0], -100);
    EXPECT_EQ(v[1], -200);
    EXPECT_EQ(v[7], -300);
    EXPECT_EQ(v[8], -400);
    EXPECT_TRUE(std::is_sorted(v.begin() + 2, v.begin() + 7));
}

TEST(Primitives, LargeDegenerateInputs) {
    ThresholdGuard guard(3);
    std::vector<int> sorted(200000);
    std::iota(sorted.begin(), sorted.end(), 0);
    sort_vector(sorted, std::less<int>{});
    expect_sorted(sorted, std::less<int>{});

    std::reverse(sorted.begin(), sorted.end());
    sort_vector(sorted, std::less<int>{});
    expect_sorted(sorted, std::less<int>{});

    std::vector<int> equal(200000, 5);
    sort_vector(equal, std::less<int>{});
    expect_sorted(equal, std::less<int>{});
}

class IntSortTest : public ThresholdTestBase {};

TEST_P(IntSortTest, RandomIntsMatchStdSort) {
    for (int n : {0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 31, 32, 100, 999, 5000}) {
        for (int rep = 0; rep < 3; ++rep)
            expect_matches_std_sort(random_ints(n, -1000, 1000), std::less<int>{});
    }
}

TEST_P(IntSortTest, FewDistinctValues) {
    for (int n : {2, 3, 10, 100, 2000})
        expect_matches_std_sort(random_ints(n, 1, 6), std::less<int>{});
}

TEST_P(IntSortTest, Descending) {
    expect_matches_std_sort(random_ints(1000, -100, 100), std::greater<int>{});
}

INSTANTIATE_TEST_SUITE_P(Thresholds, IntSortTest,
                         ::testing::Values(0, 1, 2, 3, 4, 7, 16, 64, 10000),
                         test_utils::threshold_name);

TEST(InsertSort, SmallAndDegenerate) {
    std::vector<int> empty;
    ::insert_sort(empty.data(), empty.data(), std::less<int>{});

    std::vector<int> one{9};
    ::insert_sort(one.data(), one.data() + 1, std::less<int>{});
    EXPECT_EQ(one, (std::vector<int>{9}));

    std::vector<int> rev{9, 7, 5, 3, 1, 1, 0};
    ::insert_sort(rev.data(), rev.data() + rev.size(), std::less<int>{});
    EXPECT_TRUE(std::is_sorted(rev.begin(), rev.end()));
}

TEST(InsertSort, MatchesStdSortOnRandom) {
    for (int n = 0; n < 60; ++n) {
        auto v = random_ints(n, -20, 20);
        auto expected = v;
        std::sort(expected.begin(), expected.end());
        ::insert_sort(v.data(), v.data() + v.size(), std::less<int>{});
        EXPECT_EQ(v, expected) << "n = " << n;
    }
}

TEST(MedianOfThree, AllPermutationsOfDistinct) {
    int a[3] = {1, 2, 3};
    do {
        EXPECT_EQ(::median_of_three(a[0], a[1], a[2], std::less<int>{}), 2);
    } while (std::next_permutation(a, a + 3));
}

TEST(MedianOfThree, HandlesEqualValues) {
    int a[3] = {1, 1, 2};
    do { EXPECT_EQ(::median_of_three(a[0], a[1], a[2], std::less<int>{}), 1); }
    while (std::next_permutation(a, a + 3));

    int b[3] = {1, 2, 2};
    do { EXPECT_EQ(::median_of_three(b[0], b[1], b[2], std::less<int>{}), 2); }
    while (std::next_permutation(b, b + 3));

    int c[3] = {7, 7, 7};
    EXPECT_EQ(::median_of_three(c[0], c[1], c[2], std::less<int>{}), 7);
}

TEST(MedianOfThree, WorksWithOtherComparatorAndDoesNotModifyArgs) {
    int a = 3, b = 1, c = 2;
    EXPECT_EQ(::median_of_three(a, b, c, std::greater<int>{}), 2);
    EXPECT_EQ(a, 3);
    EXPECT_EQ(b, 1);
    EXPECT_EQ(c, 2);
}