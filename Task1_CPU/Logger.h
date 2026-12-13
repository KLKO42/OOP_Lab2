#pragma once
#include <string>
#include <fstream>
#include <chrono>
#include <iostream>

class Logger {
private:
    std::ofstream logFile_;
    std::chrono::high_resolution_clock::time_point startTime_;

public:
    Logger(const std::string& filename) {
        logFile_.open(filename, std::ios::app);
        if (!logFile_.is_open()) {
            std::cerr << "Не удалось открыть файл лога!\n";
        }
    }

    ~Logger() {
        if (logFile_.is_open()) logFile_.close();
    }

    void startTimer() {
        startTime_ = std::chrono::high_resolution_clock::now();
    }

    long long getElapsedMs() const {
        auto endTime = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime_).count();
    }

    void log(const std::string& message) {
        if (logFile_.is_open()) {
            logFile_ << message << "\n";
            logFile_.flush(); 
        }
    }
};