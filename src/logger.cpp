#include "logger.h"
#include <iostream>

Logger::Logger(const std::string& filepath)
    : file_(filepath, std::ios::app) {
    if (!file_.is_open())
        throw std::runtime_error("Cannot open log file: " + filepath);
}

Logger::~Logger() {
    if (file_.is_open()) file_.close();
}

void Logger::log(const std::string& line) {
    std::lock_guard<std::mutex> lock(mtx_);
    std::cout << line << "\n";
    file_ << line << "\n";
    file_.flush();
}

void Logger::info(const std::string& line) {
    std::lock_guard<std::mutex> lock(mtx_);
    std::cout << line << "\n";
}
