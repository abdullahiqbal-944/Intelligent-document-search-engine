#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_map>
#include <vector>
using Words = std::vector<std::string>;
using Ids = std::vector<int>;

// Shared by all engines: lowercase, split on anything non-alphanumeric.
inline Words tokenize(const std::string& s) {
    Words out; std::string w;
    for (unsigned char c : s) {
        if (std::isalnum(c)) w += char(std::tolower(c));
        else if (!w.empty()) { out.push_back(w); w.clear(); }
    }
    if (!w.empty()) out.push_back(w);
    return out;
}
inline size_t heap(const std::string& s) { return s.capacity() > 15 ? s.capacity() + 1 : 0; }

// Contract: add() is called with increasing document IDs; search() takes a lowercase token.
struct LinearSearch {
    std::vector<std::pair<int, Words>> docs;
    void add(int id, const std::string& text) { docs.push_back({id, tokenize(text)}); }
    Ids search(const std::string& q, size_t& ops) const {      // O(T) comparisons
        Ids r;
        for (auto& d : docs)
            for (auto& w : d.second) { ++ops; if (w == q) { r.push_back(d.first); break; } }
        return r;
    }
    size_t bytes() const {
        size_t b = docs.capacity() * sizeof(docs[0]);
        for (auto& d : docs) { b += d.second.capacity() * sizeof(std::string); for (auto& w : d.second) b += heap(w); }
        return b;
    }
};

struct SortedIndex {
    using Entry = std::pair<std::string, Ids>;
    std::vector<Entry> index;                                  // sorted by word
    void add(int id, const std::string& text) {
        for (auto& w : tokenize(text)) {
            auto it = std::lower_bound(index.begin(), index.end(), w,
                [](const Entry& e, const std::string& k) { return e.first < k; });
            if (it == index.end() || it->first != w) it = index.insert(it, {w, {}});  // O(V) shift
            if (it->second.empty() || it->second.back() != id) it->second.push_back(id);
        }
    }
    Ids search(const std::string& q, size_t& ops) const {      // O(log V + R)
        auto it = std::lower_bound(index.begin(), index.end(), q,
            [&ops](const Entry& e, const std::string& k) { ++ops; return e.first < k; });
        return it != index.end() && it->first == q ? it->second : Ids{};
    }
    size_t bytes() const {
        size_t b = index.capacity() * sizeof(Entry);
        for (auto& e : index) b += heap(e.first) + e.second.capacity() * sizeof(int);
        return b;
    }
};

struct HashedIndex {
    std::unordered_map<std::string, Ids> index;
    void add(int id, const std::string& text) {
        for (auto& w : tokenize(text)) {
            Ids& v = index[w];
            if (v.empty() || v.back() != id) v.push_back(id);
        }
    }
    Ids search(const std::string& q, size_t& ops) const {      // average O(1 + R), worst O(V + R)
        if (index.bucket_count()) ops += index.bucket_size(index.bucket(q)); // chain length
        auto it = index.find(q);
        return it != index.end() ? it->second : Ids{};
    }
    size_t bytes() const {                                     // estimate: buckets + nodes
        size_t b = index.bucket_count() * sizeof(void*);
        for (auto& e : index) b += sizeof(e) + 2 * sizeof(void*) + heap(e.first) + e.second.capacity() * sizeof(int);
        return b;
    }
};
