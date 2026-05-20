#pragma once
#include <string>
#include <mutex>
#include <fstream>

class Logger {
public:
    explicit Logger(const std::string& filepath);
    ~Logger();

    void log(const std::string& line);   
    void info(const std::string& line);  

private:
    std::mutex mtx_;
    std::ofstream file_;
};
