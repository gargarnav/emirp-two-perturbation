#include "progress.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>

static std::string format_duration(long long seconds) {
    if (seconds < 0) return "--:--:--";
    long long h = seconds / 3600;
    long long m = (seconds % 3600) / 60;
    long long s = seconds % 60;
    std::ostringstream oss;
    if (h > 0) oss << h << "h " << m << "m " << s << "s";
    else if (m > 0) oss << m << "m " << s << "s";
    else oss << s << "s";
    return oss.str();
}

ProgressBar::ProgressBar(long long total_steps, int bar_width)
    : total_(total_steps), bar_width_(bar_width),
      start_(std::chrono::steady_clock::now())
{
    render_thread_ = std::thread(&ProgressBar::render_loop, this);
}

ProgressBar::~ProgressBar() {
    finish();
}

void ProgressBar::advance(long long delta) {
    done_.fetch_add(delta, std::memory_order_relaxed);
}

void ProgressBar::set_status(const std::string& s) {
    std::lock_guard<std::mutex> lock(status_mtx_);
    status_ = s;
}

void ProgressBar::finish() {
    if (finished_.exchange(true)) return;
    stop_.store(true);
    if (render_thread_.joinable()) render_thread_.join();
    draw(done_.load());
    std::cerr << "\n";
}

void ProgressBar::render_loop() {
    while (!stop_.load(std::memory_order_relaxed)) {
        draw(done_.load(std::memory_order_relaxed));
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
}

void ProgressBar::draw(long long done) {
    double pct = (total_ > 0) ? std::min(1.0, (double)done / total_) : 0.0;
    int filled = (int)(pct * bar_width_);

    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - start_).count();

    long long eta_sec = -1;
    if (pct > 0.001 && pct < 1.0)
        eta_sec = (long long)((elapsed / pct) * (1.0 - pct));

    std::string status_copy;
    {
        std::lock_guard<std::mutex> lock(status_mtx_);
        status_copy = status_;
    }

    std::ostringstream bar;
    bar << "\r[";
    for (int i = 0; i < bar_width_; ++i)
        bar << (i < filled ? '=' : (i == filled ? '>' : ' '));
    bar << "] ";
    bar << std::fixed << std::setprecision(1) << (pct * 100.0) << "% ";
    bar << "| elapsed " << format_duration((long long)elapsed) << " ";
    bar << "| ETA " << format_duration(eta_sec) << " ";
    if (!status_copy.empty()) bar << "| " << status_copy;

    std::string s = bar.str();
    s.resize(std::max((int)s.size(), 100), ' ');

    std::cerr << s << std::flush;
}
