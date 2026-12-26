#pragma once

#include "quicksort.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

namespace test_utils {

inline std::mt19937& rng() {
    static std::mt19937 gen{[] {
        if (const char *s = std::getenv("SORT_TEST_SEED"))
            return static_cast<unsigned>(std::stoul(s));
        return 20261212u;
    }()};
    return gen;
}

inline std::vector<int> random_ints(int n, int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    std::vector<int> v(static_cast<std::size_t>(n));
    for (int &x : v) x = dist(rng());
    return v;
}

template<class T, class Compare>
void sort_vector(std::vector<T> &v, Compare comp) {
    ::sort(v.data(), v.data() + v.size(), comp);
}

template<class T, class Compare>
void expect_sorted(const std::vector<T> &v, Compare comp) {
    EXPECT_TRUE(std::is_sorted(v.begin(), v.end(), comp)) << "not sorted, n = " << v.size();
}

template<class T, class TotalLess>
void expect_permutation(std::vector<T> before, std::vector<T> after, TotalLess total_less) {
    ASSERT_EQ(before.size(), after.size());
    std::sort(before.begin(), before.end(), total_less);
    std::sort(after.begin(), after.end(), total_less);
    EXPECT_TRUE(before == after) << "sorting changed the multiset of elements";
}

template<class T, class Compare, class TotalLess>
void check_sort(const std::vector<T> &input, Compare comp, TotalLess total_less) {
    std::vector<T> data = input;
    sort_vector(data, comp);
    expect_sorted(data, comp);
    expect_permutation(input, data, total_less);
}


template<class T, class Compare>
void expect_matches_std_sort(const std::vector<T> &input, Compare comp) {
    std::vector<T> expected = input;
    std::sort(expected.begin(), expected.end(), comp);
    std::vector<T> actual = input;
    sort_vector(actual, comp);
    EXPECT_TRUE(actual == expected) << "result differs from std::sort, n = " << input.size();
}

class ThresholdGuard {
public:
    explicit ThresholdGuard(int value) : saved_(::InsertsThreshold) { ::InsertsThreshold = value; }
    ~ThresholdGuard() { ::InsertsThreshold = saved_; }
    ThresholdGuard(const ThresholdGuard&) = delete;
    ThresholdGuard& operator=(const ThresholdGuard&) = delete;
private:
    int saved_;
};

class ThresholdTestBase : public ::testing::TestWithParam<int> {
protected:
    void SetUp() override    { saved_ = ::InsertsThreshold; ::InsertsThreshold = GetParam(); }
    void TearDown() override { ::InsertsThreshold = saved_; }
private:
    int saved_ = 3;
};

inline std::string threshold_name(const ::testing::TestParamInfo<int> &p) {
    return "threshold_" + std::to_string(p.param);
}

}