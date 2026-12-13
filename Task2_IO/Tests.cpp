#include "Crawler.h"
#include <iostream>
#include <cassert>

class TestRunner {
    int passed_ = 0;
    int failed_ = 0;
public:
    void check(bool cond, const std::string& name) {
        if (cond) { std::cout << "[PASS] " << name << "\n"; passed_++; }
        else { std::cerr << "[FAIL] " << name << "\n"; failed_++; }
    }
    void summary() const {
        std::cout << "\nИтого: " << passed_ << " пройдено, " << failed_ << " провалено.\n";
    }
};

void runTests() {
    TestRunner t;

    std::string url1 = UrlNormalizer::normalize("HTTP://Example.COM/Path#anchor");
    t.check(url1 == "http://example.com/Path", "Нормализация: приведение к нижнему регистру и удаление якоря");

    t.check(UrlNormalizer::sameSite("http://site.com/a", "http://site.com/b") == true, "SameSite: одинаковые сайты");
    t.check(UrlNormalizer::sameSite("http://site.com/a", "http://other.com/b") == false, "SameSite: разные сайты");

    Graph g;
    g.addVertex("A");
    g.addVertex("B");
    g.addEdge("A", "B");
    t.check(g.vertexCount() == 2, "Граф: количество вершин");
    t.check(g.edgeCount() == 1, "Граф: количество рёбер");

    t.summary();
}