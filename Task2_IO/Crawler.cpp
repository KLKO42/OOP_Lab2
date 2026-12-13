#include "Crawler.h"
#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <iostream>
#include <memory>
#include <algorithm>
#include <fstream>
#include <thread>
#include <chrono>

namespace net = boost::asio;
namespace beast = boost::beast;
namespace http = beast::http;
using tcp = net::ip::tcp;

class AsyncHttpDownloader {
public:
    using Callback = std::function<void(const std::string& body, const std::string& error)>;

    AsyncHttpDownloader(net::io_context& ioc) : resolver_(ioc), stream_(ioc) {}

    void download(const std::string& host, const std::string& target, Callback cb) {
        callback_ = std::move(cb);
        host_ = host;
        target_ = target;

        resolver_.async_resolve(host, "80",
            [this](beast::error_code ec, tcp::resolver::results_type results) {
                if (ec) return callback_("", "Resolve failed: " + ec.message());
                onResolve(results);
            });
    }

private:
    void onResolve(tcp::resolver::results_type results) {
        beast::get_lowest_layer(stream_).async_connect(results,
            [this](beast::error_code ec, tcp::resolver::results_type::endpoint_type) {
                if (ec) return callback_("", "Connect failed: " + ec.message());
                onConnect();
            });
    }

    void onConnect() {
        request_ = { http::verb::get, target_, 11 };
        request_.set(http::field::host, host_);
        request_.set(http::field::user_agent, "MyAsyncCrawler/1.0");

        http::async_write(stream_, request_,
            [this](beast::error_code ec, std::size_t) {
                if (ec) return callback_("", "Write failed: " + ec.message());
                onWrite();
            });
    }

    void onWrite() {
        http::async_read(stream_, buffer_, response_,
            [this](beast::error_code ec, std::size_t) {
                if (ec) return callback_("", "Read failed: " + ec.message());

                std::string body = response_.body();
                beast::get_lowest_layer(stream_).socket().shutdown(tcp::socket::shutdown_both);
                callback_(body, "");
            });
    }

    tcp::resolver resolver_;
    beast::tcp_stream stream_;
    beast::flat_buffer buffer_;
    http::request<http::empty_body> request_;
    http::response<http::string_body> response_;
    std::string host_, target_;
    Callback callback_;
};


Crawler::Crawler(boost::asio::io_context& ioc, int maxDepth, int maxPages)
    : ioc_(ioc), maxDepth_(maxDepth), maxPages_(maxPages), logger_("crawler_log.txt") {
}

void Crawler::start(const std::string& startUrl) {
    std::string normUrl = UrlNormalizer::normalize(startUrl);
    std::cout << "[Старт] Начинаем обход с: " << normUrl << "\n";
    visited_.insert(normUrl);
    processLevel({ normUrl }, 0);
}

void Crawler::processLevel(std::vector<std::string> urls, int depth) {
    if (urls.empty() || depth > maxDepth_ || pagesLoaded_ >= maxPages_) {
        std::cout << "[Завершение] Достигнут лимит глубины или страниц.\n";
        return;
    }

    std::cout << "[Уровень " << depth << "] Запускаем " << urls.size() << " запросов.\n";

    for (const auto& url : urls) {
        if (pagesLoaded_ >= maxPages_) break;
        downloadPage(url, depth);
    }
}

void Crawler::downloadPage(const std::string& url, int depth) {
    if (delayMs_ > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs_));

    std::string host, path = "/";
    size_t schemeEnd = url.find("://");
    if (schemeEnd != std::string::npos) {
        size_t hostStart = schemeEnd + 3;
        size_t pathStart = url.find('/', hostStart);
        if (pathStart == std::string::npos) {
            host = url.substr(hostStart);
        }
        else {
            host = url.substr(hostStart, pathStart - hostStart);
            path = url.substr(pathStart);
        }
    }
    else {
        std::cerr << "Некорректный URL: " << url << "\n";
        return;
    }

    graph_.addVertex(url);

    pagesLoaded_++;
    std::cout << "[GET] " << url << "\n";

    auto downloader = std::make_shared<AsyncHttpDownloader>(ioc_);

    downloader->download(host, path,
        [this, url, depth, downloader](const std::string& body, const std::string& error) {
            if (!error.empty()) {
                std::cout << "[ОШИБКА] " << url << " : " << error << "\n";
                return;
            }

            std::cout << "[OK] " << url << " Скачано (" << body.size() << " байт)\n";
            logger_.log("DONE " + url + " size=" + std::to_string(body.size()));
            auto links = extractLinks(body);
            std::cout << "[Анализ] " << url << " -> найдено ссылок: " << links.size() << "\n";

            std::vector<std::string> nextLevel;
            for (const auto& link : links) {
                std::string normLink = UrlNormalizer::normalize(link);
                if (normLink.empty()) continue;
                if (!UrlNormalizer::sameSite(url, normLink)) continue;

                graph_.addVertex(normLink);
                graph_.addEdge(url, normLink);


                if (visited_.count(normLink)) continue;

                visited_.insert(normLink);
                nextLevel.push_back(normLink);
            }

            if (!nextLevel.empty()) {
                processLevel(nextLevel, depth + 1);
            }
        });
}

std::vector<std::string> Crawler::extractLinks(const std::string& html) {
    std::vector<std::string> links;
    std::string searchStr = "<a href=\"";
    size_t pos = 0;

    while ((pos = html.find(searchStr, pos)) != std::string::npos) {
        pos += searchStr.length();
        size_t endQuote = html.find('"', pos);
        if (endQuote != std::string::npos) {
            std::string link = html.substr(pos, endQuote - pos);
            if (!link.empty() && link[0] != '#') {
                links.push_back(link);
            }
            pos = endQuote + 1;
        }
        else {
            break;
        }
    }
    return links;
}

void Graph::addVertex(const std::string& url) {
    vertices_.insert(url);
}

void Graph::addEdge(const std::string& from, const std::string& to) {
    edges_.insert({ from, to });
}

void Graph::saveJson(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Не удалось открыть файл для графа: " + path);

    out << "{\n  \"vertices\": [\n";
    int i = 0;
    for (const auto& v : vertices_) {
        out << "    \"" << v << "\"" << (++i < vertices_.size() ? "," : "") << "\n";
    }
    out << "  ],\n  \"edges\": [\n";
    i = 0;
    for (const auto& e : edges_) {
        out << "    {\"from\": \"" << e.first << "\", \"to\": \"" << e.second << "\"}"
            << (++i < edges_.size() ? "," : "") << "\n";
    }
    out << "  ]\n}\n";
    out.close();
}

void Crawler::runSync(const std::string& startUrl) {
    std::string currentUrl = UrlNormalizer::normalize(startUrl);
    graph_.addVertex(currentUrl);
    visited_.insert(currentUrl);

    std::vector<std::string> currentLevel = { currentUrl };
    int depth = 0;

    while (!currentLevel.empty() && depth <= maxDepth_ && pagesLoaded_ < maxPages_) {
        std::vector<std::string> nextLevel;

        for (const auto& url : currentLevel) {
            if (pagesLoaded_ >= maxPages_) break;
            if (delayMs_ > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs_));

            std::string host, path = "/";
            size_t schemeEnd = url.find("://");
            if (schemeEnd != std::string::npos) {
                size_t hostStart = schemeEnd + 3;
                size_t pathStart = url.find('/', hostStart);
                if (pathStart == std::string::npos) host = url.substr(hostStart);
                else { host = url.substr(hostStart, pathStart - hostStart); path = url.substr(pathStart); }
            }
            else continue;

            pagesLoaded_++;
            std::cout << "[SYNC GET] " << url << "\n";

            try {
                net::io_context ioc;
                tcp::resolver resolver(ioc);
                beast::tcp_stream stream(ioc);

                auto results = resolver.resolve(host, "80");
                stream.connect(results);

                http::request<http::empty_body> req{ http::verb::get, path, 11 };
                req.set(http::field::host, host);
                req.set(http::field::user_agent, "MySyncCrawler/1.0");

                http::write(stream, req);

                beast::flat_buffer buffer;
                http::response<http::string_body> res;
                http::read(stream, buffer, res);

                stream.socket().shutdown(tcp::socket::shutdown_both);

                std::string body = res.body();
                std::cout << "[SYNC OK] " << url << " (" << body.size() << " байт)\n";
                logger_.log("SYNC DONE " + url);

                auto links = extractLinks(body);
                for (const auto& link : links) {
                    std::string normLink = UrlNormalizer::normalize(link);
                    if (normLink.empty()) continue;
                    if (!UrlNormalizer::sameSite(url, normLink)) continue;

                    graph_.addVertex(normLink);
                    graph_.addEdge(url, normLink);

                    if (visited_.count(normLink)) continue;
                    visited_.insert(normLink);
                    nextLevel.push_back(normLink);
                }
            }
            catch (const std::exception& e) {
                std::cout << "[SYNC ОШИБКА] " << url << " : " << e.what() << "\n";
            }
        }
        currentLevel = nextLevel;
        depth++;
    }
}