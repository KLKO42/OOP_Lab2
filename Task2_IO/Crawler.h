#pragma once
#include <string>
#include <vector>
#include <set>
#include <map>
#include <functional>
#include <boost/asio.hpp>
#include <fstream>
#include <mutex>


class UrlNormalizer {
public:
    static std::string normalize(const std::string& url);
    static bool sameSite(const std::string& base, const std::string& target);
};

class Graph {
private:
    std::set<std::string> vertices_;
    std::set<std::pair<std::string, std::string>> edges_;

public:
    void addVertex(const std::string& url);
    void addEdge(const std::string& from, const std::string& to);
    void saveJson(const std::string& path) const;
    size_t vertexCount() const { return vertices_.size(); }
    size_t edgeCount() const { return edges_.size(); }
};

class SafeLogger {
private:
    std::ofstream file_;
    std::mutex mtx_;
public:
    SafeLogger(const std::string& path) : file_(path) {}
    void log(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (file_.is_open()) {
            file_ << msg << "\n";
            file_.flush();
        }
    }
};

class Crawler {
    SafeLogger logger_;
public:
    Crawler(boost::asio::io_context& ioc, int maxDepth, int maxPages);
    void start(const std::string& startUrl);

    void runSync(const std::string& startUrl);

    const Graph& getGraph() const { return graph_; }

    void setDelay(int ms) { delayMs_ = ms; }

private:
    boost::asio::io_context& ioc_;
    int maxDepth_;
    int maxPages_;
    int pagesLoaded_ = 0;
    int delayMs_ = 0;

    Graph graph_;
    std::set<std::string> visited_;

    void processLevel(std::vector<std::string> urls, int depth);
    void downloadPage(const std::string& url, int depth);
    std::vector<std::string> extractLinks(const std::string& html);
};