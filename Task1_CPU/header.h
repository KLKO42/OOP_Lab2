#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include <array>
#include <mutex>

// --- Класс изображения ---
class RgbImage {
private:
    int width_;
    int height_;
    std::vector<uint8_t> pixels_;

public:
    RgbImage(int w, int h);
    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    uint8_t* getPixelPtr(int x, int y);
    const uint8_t* getPixelPtr(int x, int y) const;
    uint8_t* getData() { return pixels_.data(); }
    const uint8_t* getData() const { return pixels_.data(); }
    size_t getTotalPixels() const { return static_cast<size_t>(width_) * height_; }
};

class PpmHandler {
public:
    static RgbImage load(const std::string& filepath);
    static void save(const RgbImage& img, const std::string& filepath);
};

struct RgbHistogram {
    std::array<size_t, 256> r{};
    std::array<size_t, 256> g{};
    std::array<size_t, 256> b{};
};

class IHistogramStrategy {
public:
    virtual ~IHistogramStrategy() = default;
    virtual RgbHistogram calculate(const RgbImage& img) = 0;
};

class SingleThreadStrategy : public IHistogramStrategy {
public:
    RgbHistogram calculate(const RgbImage& img) override;
};

class UnsafeThreadStrategy : public IHistogramStrategy {
private:
    int numThreads_;
public:
    explicit UnsafeThreadStrategy(int threads) : numThreads_(threads) {}
    RgbHistogram calculate(const RgbImage& img) override;
};

class SyncThreadStrategy : public IHistogramStrategy {
private:
    int numThreads_;
public:
    explicit SyncThreadStrategy(int threads) : numThreads_(threads) {}
    RgbHistogram calculate(const RgbImage& img) override;
};

class ContrastCorrector {
public:
    static void apply(RgbImage& img, const RgbHistogram& hist);
};

void runAllTests();