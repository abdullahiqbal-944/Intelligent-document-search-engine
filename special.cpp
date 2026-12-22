#include "engines.hpp"
#include <chrono>
#include <cstdio>
#include <random>
// 10,000 docs x 5 words: new-word arrival order, and one repeated key.
template <class E> void run(const char* a, const char* c, const std::vector<std::string>& d) {
    std::vector<double> t;
    for (int k = 0; k < 5; ++k) {
        E e; auto s = std::chrono::steady_clock::now();
        for (size_t i = 0; i < d.size(); ++i) e.add(int(i) + 1, d[i]);
        t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s).count());
    }
    std::sort(t.begin(), t.end());
    std::printf("%s,%s,%.2f,%.2f,%.2f\n", c, a, t[2], t[0], t[4]);
}
int main() {
    Words w; for (int i = 0; i < 50000; ++i) w.push_back("w" + std::to_string(100000 + i));
    std::puts("case,approach,median_ms,min_ms,max_ms");
    for (std::string c : {"sorted", "reverse", "random", "repeated"}) {
        Words v = w;
        if (c == "reverse") std::reverse(v.begin(), v.end());
        if (c == "random") std::shuffle(v.begin(), v.end(), std::mt19937(1));
        std::vector<std::string> d(10000);
        for (int i = 0; i < 50000; ++i) d[i / 5] += (c == "repeated" ? std::string("data") : v[i]) + " ";
        run<LinearSearch>("linear", c.c_str(), d); run<SortedIndex>("sorted", c.c_str(), d); run<HashedIndex>("hashed", c.c_str(), d);
    }
}
