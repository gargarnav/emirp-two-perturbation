#pragma once
#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <mutex>

class ProgressBar {
public:

    ProgressBar(long long total_steps, int bar_width = 45);
    ~ProgressBar();

    void advance(long long delta = 1);

    void set_status(const std::string& s);

    void finish();

private:
    void render_loop();
    void draw(long long done);

    long long total_;
    int bar_width_;
    std::atomic<long long> done_{0};
    std::atomic<bool> stop_{false};
    std::atomic<bool> finished_{false};

    std::mutex status_mtx_;
    std::string status_;

    std::chrono::steady_clock::time_point start_;
    std::thread render_thread_;
};
