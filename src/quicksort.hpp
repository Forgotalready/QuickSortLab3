#pragma once

#include <concepts>
#include <utility>

inline int InsertsThreshold = 9;

template<typename T, typename Compare>
    requires std::predicate<Compare, T&, T&>
void insert_sort(T *first, T *last, Compare comp) {
    if (last - first < 2) return;

    for (T *i = first + 1; i < last; ++i) {
        T value = std::move(*i);
        T *j = i;
        while (j > first && comp(value, *(j - 1))) {
            *j = std::move(*(j - 1));
            --j;
        }
        *j = std::move(value);
    }
}

template<typename T, typename Compare>
    requires std::predicate<Compare, T&, T&>
T median_of_three(T &a, T &b, T &c, Compare comp) {
    if (comp(a, b)) {
        if (comp(b, c)) return b;
        return comp(a, c) ? c : a;
    }
    if (comp(a, c)) return a;
    return comp(b, c) ? c : b;
}

template<typename T, typename Compare>
    requires std::predicate<Compare, T&, T&>
void sort(T *first, T *last, Compare comp) {
    while (first != last) {
        if (last - first <= InsertsThreshold || last - first <= 2) {
            return insert_sort(first, last, comp);
        }
        T *mid = first + (last - first) / 2;
        T pivot = median_of_three(*first, *mid, *(last - 1), comp);

        T *i = first;
        T *j = last - 1;

        do {
            while (comp(*i, pivot)) ++i;
            while (comp(pivot, *j)) --j;

            if (i <= j) {
                std::swap(*i, *j);
                ++i;
                --j;
            }
        } while (i <= j);

        auto left_part_size  = (j + 1) - first;
        auto right_part_size = last - i;

        if (right_part_size > left_part_size) {
            sort(first, j + 1, comp);
            first = j + 1;
        } else {
            sort(i, last, comp);
            last = i;
        }
    }
}