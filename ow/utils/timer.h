#pragma once
#include <chrono>

namespace ow::util{


class Timer {
    public:
    Timer() : m_start(std::chrono::high_resolution_clock::now()) {}
    float elapsedMs() const {
        auto now = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float, std::milli> elapsed = now - m_start;
        return elapsed.count();
    }
    private:
    std::chrono::high_resolution_clock::time_point m_start;

};

}