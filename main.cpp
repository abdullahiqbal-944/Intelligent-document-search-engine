#include "engines.hpp"
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

struct Document { std::string title, text; };
std::vector<Document> library;          // ID = position + 1
LinearSearch lin; SortedIndex srt; HashedIndex hsh;

bool addDocument(const std::string& path) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) { std::cout << "Invalid path: " << path << "\n"; return false; }
    std::ifstream in(path);
    std::string text((std::istreambuf_iterator<char>(in)), {}), name = fs::path(path).filename().string();
    if (tokenize(text).empty()) { std::cout << "Empty or unreadable: " << name << "\n"; return false; }
    for (auto& d : library) if (d.title == name) { std::cout << "Duplicate: " << name << "\n"; return false; }
    library.push_back({name, text});
    int id = int(library.size());
    lin.add(id, text); srt.add(id, text); hsh.add(id, text);
    return true;
}

void query(const std::string& input, int algo) {
    Words q = tokenize(input);
    if (q.size() != 1) { std::cout << "Enter exactly one keyword.\n"; return; }
    size_t ops = 0;
    auto start = Clock::now();
    Ids r = algo == 1 ? lin.search(q[0], ops) : algo == 2 ? srt.search(q[0], ops) : hsh.search(q[0], ops);
    double us = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
    std::cout << r.size() << " match(es), " << us << " us\n";
    std::vector<std::pair<long, int>> ranked;           // (frequency, id)
    for (int id : r) { Words w = tokenize(library[id - 1].text); ranked.push_back({std::count(w.begin(), w.end(), q[0]), id}); }
    std::stable_sort(ranked.begin(), ranked.end(), [](auto& a, auto& b) { return a.first > b.first; });
    for (auto& [n, id] : ranked) {
        Words w = tokenize(library[id - 1].text);
        long at = std::find(w.begin(), w.end(), q[0]) - w.begin();
        std::cout << "  [" << id << "] " << library[id - 1].title << " (x" << n << "): ...";
        for (long i = std::max(0L, at - 4); i < std::min<long>(w.size(), at + 5); ++i) std::cout << ' ' << w[i];
        std::cout << " ...\n";
    }
}

// ---------- tests ----------
int test() {
    LinearSearch l; SortedIndex s; HashedIndex h; int fails = 0;
    auto check = [&](const std::string& q, const Ids& want) {
        size_t o = 0;
        if (l.search(q, o) != want || s.search(q, o) != want || h.search(q, o) != want) { ++fails; std::cout << "FAIL " << q << "\n"; }
    };
    check("data", {});                                       // empty collection
    auto add = [&](int id, const std::string& t) { l.add(id, t); s.add(id, t); h.add(id, t); };
    add(1, "Data, DATA structures!"); check("data", {1});    // case, punctuation, repeats
    add(2, "Hash tables store data."); check("data", {1, 2}); check("hash", {2}); check("tree", {}); check("", {});
    for (int i = 3; i <= 2000; ++i) add(i, "filler w" + std::to_string(i));
    add(2001, "zebra data"); check("zebra", {2001}); check("data", {1, 2, 2001}); check("w1500", {1500});
    std::cout << (fails ? "Tests failed\n" : "All tests passed\n");
    return fails != 0;
}

// ---------- benchmark ----------
std::vector<std::string> makeDocs(int n, unsigned seed) {   // 60 words each, skewed (Zipf-like) vocabulary
    std::mt19937 rng(seed); std::uniform_real_distribution<double> u(0, 1);
    std::vector<std::string> docs(n);
    for (auto& d : docs) for (int i = 0; i < 60; ++i) d += "w" + std::to_string(int(std::pow(20000.0, u(rng)))) + " ";
    return docs;
}
template <class F> double ms(F f) { auto a = Clock::now(); f(); return std::chrono::duration<double, std::milli>(Clock::now() - a).count(); }

template <class E> void run(const char* name, int n, const std::vector<std::string>& docs,
                            const std::vector<std::string>& extra, std::ofstream& csv) {
    const char* queries[] = {"w1", "w15000", "missing"};
    for (int trial = 1; trial <= 5; ++trial) {
        E e;
        double build = ms([&] { for (int i = 0; i < n; ++i) e.add(i + 1, docs[i]); });
        size_t mem = e.bytes();
        double insert = ms([&] { for (int i = 0; i < 100; ++i) e.add(n + i + 1, extra[i]); }) / 100;
        for (auto q : queries) {
            size_t ops = 0, reps = 0, found = 0; double total = 0;
            std::string key = q;
            auto a = Clock::now();
            do { ops = 0; found = e.search(key, ops).size(); ++reps;
                 total = std::chrono::duration<double, std::micro>(Clock::now() - a).count(); } while (total < 20000);
            csv << name << ',' << n << ',' << trial << ',' << q << ',' << build << ',' << insert << ','
                << total / reps << ',' << mem << ',' << ops << ',' << found << '\n';
        }
    }
}

int bench() {
    fs::create_directories("results");
    std::ofstream csv("results/benchmark_results.csv");
    csv << "approach,docs,trial,query,build_ms,insert_ms,search_us,bytes,ops,matches\n";
    for (int n : {100, 1000, 5000, 10000, 100000}) {
        auto docs = makeDocs(n, 42), extra = makeDocs(100, 7);
        run<LinearSearch>("linear", n, docs, extra, csv);
        run<SortedIndex>("sorted", n, docs, extra, csv);
        run<HashedIndex>("hashed", n, docs, extra, csv);
        std::cout << "done " << n << std::endl;
    }
    return 0;
}

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "test") return test();
    if (mode == "bench") return bench();
    std::cout << "=== Intelligent Document Search and Retrieval System ===\n";
    std::string line, arg;
    while (std::cout << "\n1 Load folder  2 Add file  3 List  4 Search  0 Exit\n> " && std::getline(std::cin, line)) {
        if (line == "0") break;
        if (line == "1" || line == "2") {
            std::cout << "Path: "; std::getline(std::cin, arg);
            std::error_code ec;
            if (line == "2") addDocument(arg);
            else if (fs::is_directory(arg, ec)) for (auto& f : fs::directory_iterator(arg)) addDocument(f.path().string());
            else std::cout << "Not a folder.\n";
            std::cout << library.size() << " document(s) loaded.\n";
        } else if (line == "3") {
            if (library.empty()) std::cout << "No documents.\n";
            for (size_t i = 0; i < library.size(); ++i) std::cout << "  [" << i + 1 << "] " << library[i].title << "\n";
        } else if (line == "4") {
            std::cout << "Keyword: "; std::getline(std::cin, arg);
            std::cout << "Algorithm (1 linear, 2 sorted, 3 hashed): "; std::getline(std::cin, line);
            if (line == "1" || line == "2" || line == "3") query(arg, line[0] - '0'); else std::cout << "Invalid choice.\n";
        } else std::cout << "Invalid option.\n";
    }
}
