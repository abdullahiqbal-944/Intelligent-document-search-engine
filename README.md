# Intelligent Document Search and Retrieval System (C++17)
Keyword search compared three ways: linear scan, sorted inverted index, hashed inverted index.

    g++ -std=c++17 -O2 -Iinclude src/main.cpp -o search
    ./search          # menu (load data/sample_documents)
    ./search test     # correctness checks
    ./search bench    # writes results/benchmark_results.csv
    python3 plot.py   # summary CSV and charts (needs pandas, matplotlib)

T = total tokens, V = distinct words, R = matches, t = tokens in a new document (word length treated as constant).

| | Linear | Sorted | Hashed |
|-|-|-|-|
| Search, best | O(1) per matching doc, still visits every doc | O(1) | O(1 + R) |
| Search, average / worst | O(T) / O(T) | O(log V + R) | O(1 + R) / O(V + R) |
| Insert document | O(t) | O(t log V), plus O(V) per new word | O(t) average |
| Space | O(T) | O(V + postings) | O(V + postings) |

Method: synthetic skewed data, fixed seeds, 60 words per document, 5 trials, medians. Memory is an estimate from container capacities (excludes allocator overhead). Insert is the mean of 100 documents. Timings depend on hardware, compiler flags and system load, so rerun on your own machine.
