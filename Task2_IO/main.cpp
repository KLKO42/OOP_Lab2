#include "Crawler.h"
#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <chrono> 

void runTests();

int main(int argc, char** argv) {
    setlocale(LC_ALL, "Russian");

    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--test") {
            void runTests();
            runTests();
            return 0;
        }
    }

    std::string startUrl = "http://example.com/";
    int maxDepth = 2;
    int maxPages = 10;
    std::string mode = "async";
    std::string outputGraph = "graph.json";

    int delayMs = 0;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--url" && i + 1 < argc) startUrl = argv[++i];
        else if (arg == "--depth" && i + 1 < argc) maxDepth = std::stoi(argv[++i]);
        else if (arg == "--pages" && i + 1 < argc) maxPages = std::stoi(argv[++i]);
        else if (arg == "--mode" && i + 1 < argc) mode = argv[++i];
        else if (arg == "--output" && i + 1 < argc) outputGraph = argv[++i];
        else if (arg == "--delay" && i + 1 < argc) delayMs = std::stoi(argv[++i]);
    }

    std::cout << "=== МОЙ ВЕБ-КРАУЛЕР ===\n";
    std::cout << "Режим: " << mode << "\n";
    std::cout << "Стартовый URL: " << startUrl << "\n";
    std::cout << "Максимальная глубина: " << maxDepth << "\n";
    std::cout << "Максимум страниц: " << maxPages << "\n\n";

    try {
        auto startTime = std::chrono::high_resolution_clock::now();

        boost::asio::io_context ioc;
        Crawler crawler(ioc, maxDepth, maxPages);
        crawler.setDelay(delayMs);

        if (mode == "sync") {
            std::cout << "[Sync] Запуск синхронного обхода...\n";
            crawler.runSync(startUrl);
        }
        else {
            std::cout << "[Async] Запуск асинхронного обхода...\n";
            crawler.start(startUrl);
            ioc.run();
        }

        crawler.getGraph().saveJson(outputGraph);

        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();

        std::cout << "\n=== ОБХОД ЗАВЕРШЕН ===\n";
        std::cout << "Вершин: " << crawler.getGraph().vertexCount() << "\n";
        std::cout << "Ребер: " << crawler.getGraph().edgeCount() << "\n";
        std::cout << "Граф сохранен в: " << outputGraph << "\n";

        std::cout << ">>> ОБЩЕЕ ВРЕМЯ РАБОТЫ: " << duration << " мс <<<\n";

    }
    catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}