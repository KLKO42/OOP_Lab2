#include "header.h"
#include <thread>
#include <vector>
#include <cmath>

RgbHistogram SingleThreadStrategy::calculate(const RgbImage& img) {
    RgbHistogram hist;
    size_t total = img.getTotalPixels();
    const uint8_t* data = img.getData();

    for (size_t i = 0; i < total; ++i) {
        hist.r[data[i * 3 + 0]]++;
        hist.g[data[i * 3 + 1]]++;
        hist.b[data[i * 3 + 2]]++;
    }
    return hist;
}

static void workUnsafe(const RgbImage& img, int yStart, int yEnd, RgbHistogram& hist) {
    for (int y = yStart; y < yEnd; ++y) {
        for (int x = 0; x < img.getWidth(); ++x) {
            const uint8_t* px = img.getPixelPtr(x, y);
            hist.r[px[0]]++;
            hist.g[px[1]]++;
            hist.b[px[2]]++;
        }
    }
}

RgbHistogram UnsafeThreadStrategy::calculate(const RgbImage& img) {
    RgbHistogram hist;
    std::vector<std::thread> threads;
    int rowsPerThread = img.getHeight() / numThreads_;

    for (int t = 0; t < numThreads_; ++t) {
        int yStart = t * rowsPerThread;
        int yEnd = (t == numThreads_ - 1) ? img.getHeight() : yStart + rowsPerThread;
        threads.emplace_back(workUnsafe, std::cref(img), yStart, yEnd, std::ref(hist));
    }

    for (auto& th : threads) th.join();
    return hist;
}

static void workSyncLocal(const RgbImage& img, int yStart, int yEnd, RgbHistogram& localHist) {
    for (int y = yStart; y < yEnd; ++y) {
        for (int x = 0; x < img.getWidth(); ++x) {
            const uint8_t* px = img.getPixelPtr(x, y);
            localHist.r[px[0]]++;
            localHist.g[px[1]]++;
            localHist.b[px[2]]++;
        }
    }
}

RgbHistogram SyncThreadStrategy::calculate(const RgbImage& img) {
    RgbHistogram finalHist;
    std::vector<std::thread> threads;
    std::vector<RgbHistogram> localHists(numThreads_);
    int rowsPerThread = img.getHeight() / numThreads_;

    for (int t = 0; t < numThreads_; ++t) {
        int yStart = t * rowsPerThread;
        int yEnd = (t == numThreads_ - 1) ? img.getHeight() : yStart + rowsPerThread;
        threads.emplace_back(workSyncLocal, std::cref(img), yStart, yEnd, std::ref(localHists[t]));
    }

    for (auto& th : threads) th.join();

    for (int t = 0; t < numThreads_; ++t) {
        for (int i = 0; i < 256; ++i) {
            finalHist.r[i] += localHists[t].r[i];
            finalHist.g[i] += localHists[t].g[i];
            finalHist.b[i] += localHists[t].b[i];
        }
    }

    return finalHist;
}

static std::array<uint8_t, 256> buildLut(const std::array<size_t, 256>& channelHist, size_t totalPixels) {
    std::array<size_t, 256> cdf{};
    std::array<uint8_t, 256> lut{};

    cdf[0] = channelHist[0];
    for (int i = 1; i < 256; ++i) {
        cdf[i] = cdf[i - 1] + channelHist[i];
    }

    size_t cdf_min = 0;
    for (int i = 0; i < 256; ++i) {
        if (cdf[i] > 0) {
            cdf_min = cdf[i];
            break;
        }
    }

    if (totalPixels == cdf_min) {
        for (int i = 0; i < 256; ++i) lut[i] = static_cast<uint8_t>(i);
        return lut;
    }

    double denom = static_cast<double>(totalPixels - cdf_min);
    for (int i = 0; i < 256; ++i) {
        if (cdf[i] < cdf_min) {
            lut[i] = 0;
        }
        else {
            double val = 255.0 * (cdf[i] - cdf_min) / denom;
            lut[i] = static_cast<uint8_t>(std::round(val));
        }
    }
    return lut;
}

void ContrastCorrector::apply(RgbImage& img, const RgbHistogram& hist) {
    size_t N = img.getTotalPixels();

    auto lutR = buildLut(hist.r, N);
    auto lutG = buildLut(hist.g, N);
    auto lutB = buildLut(hist.b, N);

    uint8_t* data = img.getData();
    for (size_t i = 0; i < N; ++i) {
        data[i * 3 + 0] = lutR[data[i * 3 + 0]];
        data[i * 3 + 1] = lutG[data[i * 3 + 1]];
        data[i * 3 + 2] = lutB[data[i * 3 + 2]];
    }
}