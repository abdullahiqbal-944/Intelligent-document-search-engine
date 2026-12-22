// Browser UI for the same three engines. Runs only on this computer: http://localhost:8080
#include "engines.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#ifdef _WIN32
  #include <winsock2.h>
  using Sock = SOCKET;
#else
  #include <arpa/inet.h>
  #include <sys/socket.h>
  #include <unistd.h>
  using Sock = int;
  #define closesocket close
#endif
namespace fs = std::filesystem;

struct Document { std::string title; Words words; };
std::vector<Document> library;
LinearSearch lin; SortedIndex srt; HashedIndex hsh;

std::string esc(const std::string& s) {
    std::string o;
    for (unsigned char c : s) { if (c == '"' || c == '\\') o += '\\'; if (c >= 32) o += char(c); }
    return o;
}

template <class E> std::string timed(const E& e, const std::string& q, Ids& ids) {
    size_t ops = 0;
    auto a = std::chrono::steady_clock::now();
    for (int i = 0; i < 1000; ++i) { ops = 0; ids = e.search(q, ops); }
    double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count() / 1000;
    return "{\"us\":" + std::to_string(us) + ",\"ops\":" + std::to_string(ops) + ",\"matches\":" + std::to_string(ids.size()) + "}";
}

std::string search(const std::string& input) {
    Words t = tokenize(input);
    if (t.size() != 1) return "{\"error\":\"Enter exactly one keyword.\"}";
    Ids a, b, c;
    std::string j = "{\"linear\":" + timed(lin, t[0], a);
    j += ",\"sorted\":" + timed(srt, t[0], b);
    j += ",\"hashed\":" + timed(hsh, t[0], c);
    j += std::string(",\"same\":") + (a == b && b == c ? "true" : "false") + ",\"results\":[";
    std::vector<std::pair<long, int>> rank;
    for (int id : c) { auto& w = library[id - 1].words; rank.push_back({long(std::count(w.begin(), w.end(), t[0])), id}); }
    std::stable_sort(rank.begin(), rank.end(), [](auto& x, auto& y) { return x.first > y.first; });
    for (size_t k = 0; k < rank.size(); ++k) {
        auto& d = library[rank[k].second - 1];
        long at = std::find(d.words.begin(), d.words.end(), t[0]) - d.words.begin();
        std::string snip;
        for (long i = std::max(0L, at - 5); i < std::min<long>(d.words.size(), at + 8); ++i) snip += d.words[i] + " ";
        j += std::string(k ? "," : "") + "{\"id\":" + std::to_string(rank[k].second) + ",\"title\":\"" + esc(d.title)
           + "\",\"count\":" + std::to_string(rank[k].first) + ",\"snippet\":\"" + esc(snip) + "\"}";
    }
    return j + "]}";
}

std::string decode(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() && std::isxdigit((unsigned char)s[i + 1]) && std::isxdigit((unsigned char)s[i + 2])) {
            o += char(std::stoi(s.substr(i + 1, 2), nullptr, 16)); i += 2;
        } else o += s[i];
    }
    return o;
}

int main() {
    std::error_code ec;
    for (auto& f : fs::directory_iterator("data/sample_documents", ec)) {
        std::ifstream in(f.path());
        std::string text((std::istreambuf_iterator<char>(in)), {});
        Words w = tokenize(text);
        if (w.empty()) continue;
        library.push_back({f.path().filename().string(), w});
        int id = int(library.size());
        lin.add(id, text); srt.add(id, text); hsh.add(id, text);
    }
    if (library.empty()) { std::cout << "No documents found. Run from the project folder.\n"; return 1; }
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    Sock server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET; addr.sin_port = htons(8080); addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(server, (sockaddr*)&addr, sizeof(addr)) != 0 || listen(server, 8) != 0) { std::cout << "Port 8080 is busy.\n"; return 1; }
    std::cout << library.size() << " documents loaded. Open http://localhost:8080  (Ctrl+C to stop)" << std::endl;
    while (true) {
        Sock c = accept(server, nullptr, nullptr);
        // Browsers may open idle connections; do not let one block the server.
#ifdef _WIN32
        DWORD wait = 500;
#else
        timeval wait{0, 500000};
#endif
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof(wait));
        char buf[4096];
        int n = recv(c, buf, sizeof(buf), 0);
        if (n > 0) {
            std::string req(buf, n), body, type = "application/json";
            std::string path = req.substr(0, req.find(" HTTP"));
            if (path.rfind("GET /search?q=", 0) == 0) body = search(decode(path.substr(14)));
            else {
                type = "text/html";
                std::ifstream page("web/index.html");
                body.assign(std::istreambuf_iterator<char>(page), {});
            }
            std::string res = "HTTP/1.1 200 OK\r\nContent-Type: " + type + "; charset=utf-8\r\nContent-Length: "
                            + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
            send(c, res.data(), int(res.size()), 0);
        }
        closesocket(c);
    }
}
