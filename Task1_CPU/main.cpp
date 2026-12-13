#include "header.h"
#include "Logger.h"
#include <iostream>
#include <memory>
#include <numeric>
#include <clocale>
#include <stdexcept>

struct Config {
    std::string inputPath;
    std::string outputPath;
    int mode = 1;
    int threads = 1;
    bool runTests = false;
};

Config parseArgs(int argc, char** argv) {
    Config cfg;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--input" && i + 1 < argc) cfg.inputPath = argv[++i];
        else if (arg == "--output" && i + 1 < argc) cfg.outputPath = argv[++i];
        else if (arg == "--mode" && i + 1 < argc) cfg.mode = std::stoi(argv[++i]);
        else if (arg == "--threads" && i + 1 < argc) cfg.threads = std::stoi(argv[++i]);
        else if (arg == "--test") cfg.runTests = true;
    }
    return cfg;
}

int main(int argc, char** argv) {
    setlocale(LC_ALL, "Russian");

    Config cfg = parseArgs(argc, argv);

    if (cfg.runTests) {
        runAllTests();
        return 0;
    }

    if (cfg.inputPath == "generate") {
        std::cout << "Генерация тестовой картинки 3000x3000... Подождите...\n";
        RgbImage bigImg(3000, 3000);
        for (size_t i = 0; i < bigImg.getTotalPixels() * 3; ++i) {
            bigImg.getData()[i] = static_cast<uint8_t>((i * 7) % 256);
        }
        PpmHandler::save(bigImg, "big_test.ppm");
        std::cout << "[УСПЕХ] Сохранено в big_test.ppm\n";
        return 0;
    }

    if (cfg.inputPath.empty() || cfg.outputPath.empty()) {
        std::cerr << "Использование: --input <path> --output <path> [--mode 1|2|3] [--threads N]\n";
        return 1;
    }
    if (cfg.mode < 1 || cfg.mode > 3) {
        std::cerr << "Ошибка: Режим должен быть 1, 2 или 3.\n";
        return 1;
    }
    if (cfg.mode > 1 && cfg.threads <= 0) {
        std::cerr << "Ошибка: Количество потоков должно быть > 0.\n";
        return 1;
    }

    Logger logger("log.txt");
    logger.log("========================================");
    logger.log("Запуск программы. Режим: " + std::to_string(cfg.mode) + ", Потоков: " + std::to_string(cfg.threads));

    try {
        logger.startTimer();
        RgbImage img = PpmHandler::load(cfg.inputPath);
        long long loadTime = logger.getElapsedMs();
        logger.log("Время загрузки: " + std::to_string(loadTime) + " мс");

        std::unique_ptr<IHistogramStrategy> strategy;
        if (cfg.mode == 1) strategy = std::make_unique<SingleThreadStrategy>();
        else if (cfg.mode == 2) strategy = std::make_unique<UnsafeThreadStrategy>(cfg.threads);
        else if (cfg.mode == 3) strategy = std::make_unique<SyncThreadStrategy>(cfg.threads);

        logger.startTimer();
        RgbHistogram hist = strategy->calculate(img);
        long long histTime = logger.getElapsedMs();
        logger.log("Время подсчета гистограммы: " + std::to_string(histTime) + " мс");

        size_t N = img.getTotalPixels();
        size_t sumR = std::accumulate(hist.r.begin(), hist.r.end(), 0ULL);
        size_t sumG = std::accumulate(hist.g.begin(), hist.g.end(), 0ULL);
        size_t sumB = std::accumulate(hist.b.begin(), hist.b.end(), 0ULL);

        if (sumR != N || sumG != N || sumB != N) {
            std::cout << "[ВНИМАНИЕ] Обнаружена гонка данных (Race Condition)!\n";
            logger.log("[ОШИБКА] Гонка данных! Ожидалось: " + std::to_string(N));
        }
        else {
            std::cout << "[ОК] Гистограмма корректна (сумма = количеству пикселей).\n";
            logger.log("[ОК] Гистограмма корректна.");
        }

        logger.startTimer();
        ContrastCorrector::apply(img, hist);
        long long correctTime = logger.getElapsedMs();
        logger.log("Время коррекции: " + std::to_string(correctTime) + " мс");

        logger.startTimer();
        PpmHandler::save(img, cfg.outputPath);
        long long saveTime = logger.getElapsedMs();
        logger.log("Время сохранения: " + std::to_string(saveTime) + " мс");

        logger.log("Общее время работы: " + std::to_string(loadTime + histTime + correctTime + saveTime) + " мс");
        logger.log("========================================\n");

        std::cout << "[УСПЕХ] Обработка завершена. Результат в: " << cfg.outputPath << "\n";
        std::cout << "Подробный лог записан в файл log.txt\n";

    }
    catch (const std::exception& e) {
        std::cerr << "Ошибка выполнения: " << e.what() << "\n";
        logger.log("Критическая ошибка: " + std::string(e.what()));
        return 1;
    }

    return 0;
}