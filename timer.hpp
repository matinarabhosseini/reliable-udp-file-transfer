#ifndef TIMER_HPP
#define TIMER_HPP

#include <chrono>

class Timer {
private:
    std::chrono::time_point<std::chrono::steady_clock> start_time;
public:
    void start() {
        start_time = std::chrono::steady_clock::now();
    }
    
    
    long long elapsed_ms() const {
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time).count();
    }
};

#endif
