#include "sort_test_utils.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <ostream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace types {

struct Record {
    int key;
    std::string payload;
    bool operator==(const Record&) const = default;
};

inline std::ostream& operator<<(std::ostream &os, const Record &r) {
    return os << '{' << r.key << ", \"" << r.payload << "\"}";
}

inline const auto by_key = [](const Record &a, const Record &b) { return a.key < b.key; };
inline const auto total_less = [](const Record &a, const Record &b) {
    return std::tie(a.key, a.payload) < std::tie(b.key, b.payload);
};

struct Point {
    double x, y;
    bool operator==(const Point&) const = default;
};

struct NoDefault {
    int value;
    explicit NoDefault(int v) : value(v) {}
    bool operator==(const NoDefault&) const = default;
};

struct Tracker {
    inline static int live = 0;
    inline static int copies = 0;
    inline static int moves = 0;

    int id;
    explicit Tracker(int id) : id(id) { ++live; }
    Tracker(const Tracker &o) : id(o.id) { ++live; ++copies; }
    Tracker(Tracker &&o) noexcept : id(o.id) { o.id = -1; ++live; ++moves; }
    Tracker& operator=(const Tracker &o) { id = o.id; ++copies; return *this; }
    Tracker& operator=(Tracker &&o) noexcept { id = o.id; o.id = -1; ++moves; return *this; }
    ~Tracker() { --live; }
    bool operator==(const Tracker &o) const { return id == o.id; }
};

inline std::vector<Record> make_records(int n, int distinct_keys) {
    std::vector<Record> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        v.push_back(Record{i % std::max(1, distinct_keys), "item_" + std::to_string(i)});
    std::shuffle(v.begin(), v.end(), test_utils::rng());
    return v;
}

inline std::vector<std::string> random_strings(int n, int max_len) {
    std::uniform_int_distribution<int> len(0, max_len), ch('a', 'z');
    std::vector<std::string> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        std::string s;
        int k = len(test_utils::rng());
        for (int j = 0; j < k; ++j) s += static_cast<char>(ch(test_utils::rng()));
        v.push_back(std::move(s));
    }
    return v;
}

bool record_less_fn(const Record &a, const Record &b) { return a.key < b.key; }
struct RecordLessFunctor {
    bool operator()(const Record &a, const Record &b) const { return a.key < b.key; }
};

}

TEST(ComplexTypes, StdStringsDefaultOrder) {
    std::vector<std::string> v{"pear", "apple", "", "banana", "apple", "cherry", "a", "aa"};
    test_utils::expect_matches_std_sort(v, std::less<std::string>{});
}

TEST(ComplexTypes, StringsBeyondSso) {
    std::vector<std::string> v;
    for (int i = 0; i < 300; ++i)
        v.emplace_back(static_cast<std::size_t>(i % 60), static_cast<char>('a' + i % 26));
    std::shuffle(v.begin(), v.end(), test_utils::rng());
    test_utils::expect_matches_std_sort(v, std::less<std::string>{});
}

TEST(ComplexTypes, StringsByLengthWithTies) {
    std::vector<std::string> v{"bbb", "a", "cc", "dd", "x", "aaaa", ""};
    auto by_size = [](const std::string &a, const std::string &b) { return a.size() < b.size(); };
    test_utils::check_sort(v, by_size, std::less<std::string>{});
}

TEST(ComplexTypes, StringsUseByteOrder) {
    std::vector<std::string> v{"apple", "Zebra", "Apple", "apple2", "9", "_", ""};
    test_utils::sort_vector(v, std::less<std::string>{});
    const std::vector<std::string> expected{"", "9", "Apple", "Zebra", "_", "apple", "apple2"};
    EXPECT_EQ(v, expected);
}

TEST(ComplexTypes, RandomStrings) {
    test_utils::expect_matches_std_sort(types::random_strings(500, 30), std::less<std::string>{});
}

TEST(ComplexTypes, RecordsByKey) {
    test_utils::check_sort(types::make_records(1000, 10), types::by_key, types::total_less);
}

TEST(ComplexTypes, RecordsAllKeysEqual) {
    test_utils::check_sort(types::make_records(500, 1), types::by_key, types::total_less);
}

TEST(ComplexTypes, RecordsDescending) {
    auto desc = [](const types::Record &a, const types::Record &b) { return a.key > b.key; };
    test_utils::check_sort(types::make_records(300, 20), desc, types::total_less);
}

TEST(ComplexTypes, PointsLexicographic) {
    std::vector<types::Point> v{{1.0, 2.0}, {0.5, -1.0}, {1.0, -3.0}, {0.0, 0.0}, {0.5, -1.0}};
    auto lex = [](const types::Point &a, const types::Point &b) {
        return std::tie(a.x, a.y) < std::tie(b.x, b.y);
    };
    test_utils::expect_matches_std_sort(v, lex);
}

TEST(ComplexTypes, PointsByRadiusWithTies) {
    std::vector<types::Point> v{{1, 0}, {0, 1}, {2, 2}, {-1, 0}, {0, 0}, {3, 4}};
    auto by_r2 = [](const types::Point &a, const types::Point &b) {
        return a.x * a.x + a.y * a.y < b.x * b.x + b.y * b.y;
    };
    auto lex = [](const types::Point &a, const types::Point &b) {
        return std::tie(a.x, a.y) < std::tie(b.x, b.y);
    };
    test_utils::check_sort(v, by_r2, lex);
}

TEST(ComplexTypes, PairsComparedByFirstOnly) {
    std::vector<std::pair<int, std::string>> v{{3, "c"}, {1, "a"}, {3, "z"}, {2, "b"}, {1, "b"}};
    auto by_first = [](const auto &a, const auto &b) { return a.first < b.first; };
    test_utils::check_sort(v, by_first, std::less<std::pair<int, std::string>>{});
}

TEST(ComplexTypes, VectorsAsElements) {
    std::vector<std::vector<int>> v{{3, 1, 2}, {}, {1}, {2, 2}, {1, 0, 0, 0}, {}};
    auto by_size = [](const std::vector<int> &a, const std::vector<int> &b) { return a.size() < b.size(); };
    test_utils::check_sort(v, by_size, std::less<std::vector<int>>{});
}

TEST(ComplexTypes, TypeWithoutDefaultConstructor) {
    std::vector<types::NoDefault> v;
    for (int x : {5, 1, 4, 1, 3, 2}) v.emplace_back(x);
    auto less = [](const types::NoDefault &a, const types::NoDefault &b) { return a.value < b.value; };
    test_utils::expect_matches_std_sort(v, less);
}

TEST(ComplexTypes, TrackerQuicksortPath) {
    using types::Tracker;
    ASSERT_EQ(Tracker::live, 0) << "objects leaked from a previous test";
    Tracker::copies = Tracker::moves = 0;
    {
        test_utils::ThresholdGuard guard(3);
        std::vector<Tracker> v;
        v.reserve(300);
        for (int i = 0; i < 300; ++i) v.emplace_back(i);
        std::shuffle(v.begin(), v.end(), test_utils::rng());

        auto by_id = [](const Tracker &a, const Tracker &b) { return a.id < b.id; };
        test_utils::sort_vector(v, by_id);

        test_utils::expect_sorted(v, by_id);
        EXPECT_EQ(Tracker::live, 300);        // no leaks, no double deletes
        EXPECT_EQ(std::count_if(v.begin(), v.end(), [](const Tracker &t) { return t.id == -1; }), 0)
            << "moved-from holes left in the array";
        for (int i = 0; i < 300; ++i) EXPECT_EQ(v[static_cast<std::size_t>(i)].id, i);
        EXPECT_GT(Tracker::moves, 0);
    }
    EXPECT_EQ(Tracker::live, 0);
}

TEST(ComplexTypes, TrackerInsertionPath) {
    using types::Tracker;
    ASSERT_EQ(Tracker::live, 0);
    Tracker::copies = Tracker::moves = 0;
    {
        test_utils::ThresholdGuard guard(1000);   // whole array goes to insertion sort
        std::vector<Tracker> v;
        v.reserve(100);
        for (int i = 99; i >= 0; --i) v.emplace_back(i);

        auto by_id = [](const Tracker &a, const Tracker &b) { return a.id < b.id; };
        test_utils::sort_vector(v, by_id);

        test_utils::expect_sorted(v, by_id);
        EXPECT_EQ(Tracker::live, 100);
        EXPECT_EQ(std::count_if(v.begin(), v.end(), [](const Tracker &t) { return t.id == -1; }), 0);
        for (int i = 0; i < 100; ++i) EXPECT_EQ(v[static_cast<std::size_t>(i)].id, i);
        EXPECT_GT(Tracker::moves, 0);
    }
    EXPECT_EQ(Tracker::live, 0);
}

TEST(InsertSort, IsStableForEqualKeys) {
    std::vector<types::Record> v;
    for (int i = 0; i < 50; ++i) v.push_back(types::Record{i % 5, std::to_string(i)});
    std::shuffle(v.begin(), v.end(), test_utils::rng());

    std::array<std::vector<std::string>, 5> before, after;
    for (const auto &r : v) before[static_cast<std::size_t>(r.key)].push_back(r.payload);

    ::insert_sort(v.data(), v.data() + v.size(), types::by_key);

    for (const auto &r : v) after[static_cast<std::size_t>(r.key)].push_back(r.payload);
    EXPECT_TRUE(std::is_sorted(v.begin(), v.end(), types::by_key));
    EXPECT_EQ(before, after) << "insertion sort lost stability";
    // sort() itself is quicksort-based and unstable, so stability is not required there
}

TEST(ComplexTypes, DifferentComparatorForms) {
    auto v = types::make_records(200, 15);
    test_utils::check_sort(v, [](types::Record a, types::Record b) { return a.key < b.key; },
                           types::total_less);                                  // lambda by value
    test_utils::check_sort(v, types::by_key, types::total_less);                 // by const ref
    test_utils::check_sort(v, &types::record_less_fn, types::total_less);        // function pointer
    test_utils::check_sort(v, types::RecordLessFunctor{}, types::total_less);    // functor
    test_utils::check_sort(v,
        std::function<bool(const types::Record&, const types::Record&)>(types::record_less_fn),
        types::total_less);                                                     // std::function
}

TEST(ComplexTypes, StatefulComparator) {
    struct ByMod {
        int mod;
        bool operator()(const types::Record &a, const types::Record &b) const {
            return a.key % mod < b.key % mod;
        }
    };
    test_utils::check_sort(types::make_records(400, 40), ByMod{7}, types::total_less);
}

class ComplexSortTest : public test_utils::ThresholdTestBase {};

TEST_P(ComplexSortTest, RecordsWithManyDuplicateKeys) {
    for (int n : {0, 1, 2, 3, 5, 10, 50, 300, 2000})
        test_utils::check_sort(types::make_records(n, 5), types::by_key, types::total_less);
}

TEST_P(ComplexSortTest, Strings) {
    for (int n : {0, 1, 2, 5, 20, 200, 1000})
        test_utils::expect_matches_std_sort(types::random_strings(n, 25), std::less<std::string>{});
}

TEST_P(ComplexSortTest, PairsByFirst) {
    std::vector<std::pair<int, std::string>> v;
    auto keys = test_utils::random_ints(500, 0, 9);
    for (int k : keys) v.emplace_back(k, "p" + std::to_string(k));
    auto by_first = [](const auto &a, const auto &b) { return a.first < b.first; };
    test_utils::check_sort(v, by_first, std::less<std::pair<int, std::string>>{});
}

INSTANTIATE_TEST_SUITE_P(Thresholds, ComplexSortTest,
                         ::testing::Values(0, 1, 2, 3, 4, 7, 16, 64, 10000),
                         test_utils::threshold_name);