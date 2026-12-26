#include "quicksort.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <vector>

void fill_random_array(int *arr, int size, unsigned seed = 12345) {
    std::mt19937 gen{seed};
    std::uniform_int_distribution<int> dist(0, 1'000'000'000);
    for (int i = 0; i < size; i++) arr[i] = dist(gen);
}

void fill_reversed_array(int *arr, int size) {
    for (int i = 0; i < size; i++) arr[i] = size - i;
}

void run_curve(const std::string &method, std::size_t max_n, int rounds, std::size_t total) {
    const bool insertion = (method == "insertion");
    auto less = [](int a, int b) { return a < b; };
    InsertsThreshold = 1;
    volatile int sink = 0;

    std::cout << "n,ns\n";
    std::size_t n = 2;
    while (n <= max_n) {
        const std::size_t batch = std::max<std::size_t>(1, total / n);
        std::vector<int> source(batch * n), work(batch * n);
        fill_random_array(source.data(), static_cast<int>(source.size()));

        auto run = [&]() {
            std::copy(source.begin(), source.end(), work.begin());
            int *p = work.data();
            auto t0 = std::chrono::steady_clock::now();
            if (insertion) for (std::size_t k = 0; k < batch; ++k, p += n) insert_sort(p, p + n, less);
            else for (std::size_t k = 0; k < batch; ++k, p += n) sort(p, p + n, less);
            auto t1 = std::chrono::steady_clock::now();
            sink = sink + work.front() + work.back();
            return std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(batch);
        };

        run();
        std::vector<double> t;
        for (int r = 0; r < rounds; ++r) t.push_back(run());
        std::nth_element(t.begin(), t.begin() + static_cast<std::ptrdiff_t>(t.size() / 2), t.end());
        std::cout << n << ',' << t[t.size() / 2] << '\n';

        n = n < 64 ? n + 1 : static_cast<std::size_t>(static_cast<double>(n) * 1.12) + 1;
    }
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "usage:\n"
                  << "  " << argv[0] << " <insertion|hoare> <max_n> [rounds=7] [total=1000000]   # кривая время(n), CSV в stdout\n"
                  << "  " << argv[0] << " <threshold> <size> [random|reversed]                  # одна сортировка\n";
        return 1;
    }

    const std::string first = argv[1];
    if (first == "insertion" || first == "hoare") {
        const std::size_t max_n = std::stoull(argv[2]);
        const int rounds = argc > 3 ? std::stoi(argv[3]) : 7;
        const std::size_t total = argc > 4 ? std::stoull(argv[4]) : 1'000'000;
        run_curve(first, max_n, rounds, total);
        return 0;
    }

    InsertsThreshold = std::stoi(argv[1]);
    int size = std::stoi(argv[2]);
    const std::string dist = argc > 3 ? argv[3] : "random";

    int *arr = new int[size];
    if (dist == "reversed") fill_reversed_array(arr, size);
    else fill_random_array(arr, size);
    sort(arr, arr + size, [](int a, int b) { return a < b; });

    if (!std::is_sorted(arr, arr + size)) {
        std::cerr << "NOT SORTED\n";
        delete[] arr;
        return 2;
    }
    delete[] arr;
    return 0;
}
