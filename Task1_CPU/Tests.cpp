#include "header.h"
#include <iostream>
#include <cmath>
#include <cassert>

class TestRunner {
private:
    int passed_ = 0;
    int failed_ = 0;

public:
    void check(bool condition, const std::string& testName) {
        if (condition) {
            std::cout << "[PASS] " << testName << "\n";
            passed_++;
        }
        else {
            std::cerr << "[FAIL] " << testName << "\n";
            failed_++;
        }
    }

    void printSummary() const {
        std::cout << "\n=== ИТОГИ ТЕСТОВ ===\n";
        std::cout << "Пройдено: " << passed_ << "\n";
        std::cout << "Провалено: " << failed_ << "\n";
    }

    int getFailedCount() const { return failed_; }
};

void runAllTests() {
    TestRunner runner;

    try {
        RgbImage img(10, 10);
        runner.check(img.getWidth() == 10 && img.getHeight() == 10, "Создание RgbImage (10x10)");
        runner.check(img.getTotalPixels() == 100, "Подсчет общего количества пикселей");
    }
    catch (...) {
        runner.check(false, "Создание RgbImage вызвало исключение");
    }

    try {
        RgbImage badImg(0, 10);
        runner.check(false, "Создание RgbImage с шириной 0 должно выбрасывать исключение");
    }
    catch (const std::invalid_argument&) {
        runner.check(true, "Создание RgbImage с шириной 0 выбрасывает исключение");
    }

    {
        RgbImage img(2, 2);
        for (size_t i = 0; i < img.getTotalPixels(); ++i) {
            img.getData()[i * 3 + 0] = 128;
            img.getData()[i * 3 + 1] = 128;
            img.getData()[i * 3 + 2] = 128;
        }

        RgbHistogram hist;
        hist.r[128] = 4; hist.g[128] = 4; hist.b[128] = 4;

        ContrastCorrector::apply(img, hist);

        bool unchanged = true;
        for (size_t i = 0; i < img.getTotalPixels() * 3; ++i) {
            if (img.getData()[i] != 128) unchanged = false;
        }
        runner.check(unchanged, "Однотонное изображение не меняется после коррекции");
    }

    {
        RgbImage img(2, 2);
        uint8_t data[] = { 100, 50, 10,  100, 50, 20,  150, 50, 30,  150, 50, 40 };
        for (int i = 0; i < 12; ++i) img.getData()[i] = data[i];

        RgbHistogram hist;
        hist.r[100] = 2; hist.r[150] = 2;
        hist.g[50] = 4;
        hist.b[10] = 1; hist.b[20] = 1; hist.b[30] = 1; hist.b[40] = 1;

        ContrastCorrector::apply(img, hist);

        runner.check(img.getData()[0] == 0, "Коррекция: пик 100 стал 0 (красный)");
        runner.check(img.getData()[6] == 255, "Коррекция: пик 150 стал 255 (красный)");
    }

    {
        RgbImage img(10, 10);
        for (size_t i = 0; i < img.getTotalPixels() * 3; ++i) {
            img.getData()[i] = static_cast<uint8_t>(i % 256);
        }

        SingleThreadStrategy single;
        SyncThreadStrategy sync(4);

        RgbHistogram h1 = single.calculate(img);
        RgbHistogram h4 = sync.calculate(img);

        bool match = true;
        for (int i = 0; i < 256; ++i) {
            if (h1.r[i] != h4.r[i] || h1.g[i] != h4.g[i] || h1.b[i] != h4.b[i]) {
                match = false;
                break;
            }
        }
        runner.check(match, "Гистограмма (1 поток) совпадает с гистограммой (4 потока + Mutex)");
    }

    {
        RgbImage img(5, 5);
        for (size_t i = 0; i < img.getTotalPixels() * 3; ++i) {
            img.getData()[i] = static_cast<uint8_t>((i * 17) % 256);
        }

        RgbHistogram h1 = SingleThreadStrategy().calculate(img);
        RgbHistogram h2 = SingleThreadStrategy().calculate(img);

        bool match = (h1.r == h2.r && h1.g == h2.g && h1.b == h2.b);
        runner.check(match, "Воспроизводимость: повторный подсчет дает те же результаты");
    }

    runner.printSummary();

}