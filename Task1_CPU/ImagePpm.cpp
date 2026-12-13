#include "header.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>


RgbImage::RgbImage(int w, int h) : width_(w), height_(h) {
    if (w <= 0 || h <= 0) {
        throw std::invalid_argument("Ширина и высота должны быть больше нуля");
    }
    pixels_.resize(static_cast<size_t>(w) * h * 3);
}

uint8_t* RgbImage::getPixelPtr(int x, int y) {
    return pixels_.data() + (static_cast<size_t>(y) * width_ + x) * 3;
}

const uint8_t* RgbImage::getPixelPtr(int x, int y) const {
    return pixels_.data() + (static_cast<size_t>(y) * width_ + x) * 3;
}


RgbImage PpmHandler::load(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Не удалось открыть файл: " + filepath);
    }

    std::string format;
    file >> format;
    if (format != "P6") {
        throw std::runtime_error("Поддерживается только формат P6 (бинарный PPM)");
    }

    int w, h, maxVal;
    file >> w >> h >> maxVal;

    file.ignore(1);

    if (maxVal != 255) {
        throw std::runtime_error("Поддерживается только 8-битный цвет (maxval = 255)");
    }

    RgbImage img(w, h);
    file.read(reinterpret_cast<char*>(img.getData()), img.getTotalPixels() * 3);

    if (!file) {
        throw std::runtime_error("Ошибка при чтении пикселей (файл поврежден?)");
    }

    return img;
}

void PpmHandler::save(const RgbImage& img, const std::string& filepath) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Не удалось создать файл: " + filepath);
    }

    file << "P6\n" << img.getWidth() << " " << img.getHeight() << "\n255\n";

    file.write(reinterpret_cast<const char*>(img.getData()), img.getTotalPixels() * 3);
}