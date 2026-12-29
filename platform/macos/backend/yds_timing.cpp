// Portable replacement for delta-studio's yds_timing.cpp

#include "yds_timing.h"

#include <chrono>

ysTimingSystem *ysTimingSystem::g_instance = nullptr;

uint64_t SystemTime() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
}

ysTimingSystem::ysTimingSystem() {
    SetPrecisionMode(Precision::Microsecond);
    Initialize();
}

ysTimingSystem::~ysTimingSystem() {
    /* void */
}

uint64_t ysTimingSystem::GetTime() {
    return SystemTime();
}

unsigned long long ysTimingSystem::GetClock() {
    uint64_t ticks;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(ticks));
    return ticks;
}

void ysTimingSystem::SetPrecisionMode(Precision mode) {
    m_precisionMode = mode;
    m_div = (mode == Precision::Millisecond) ? 1000.0 : 1000000.0;
}

double ysTimingSystem::ConvertToSeconds(uint64_t t_u) {
    return t_u / m_div;
}

void ysTimingSystem::Update() {
    if (!m_isPaused) ++m_frameNumber;

    const uint64_t thisTime = GetTime();
    m_lastFrameDuration = thisTime - m_lastFrameTimestamp;
    m_lastFrameTimestamp = thisTime;

    const uint64_t thisClock = GetClock();
    m_lastFrameClockTicks = thisClock - m_lastFrameClockstamp;
    m_lastFrameClockstamp = thisClock;

    if (m_frameNumber > 1) {
        const double duration = m_lastFrameDuration / m_div;
        if (m_averageFrameDuration <= 0) {
            m_averageFrameDuration = duration;
        }
        else {
            m_averageFrameDuration = 0.95 * m_averageFrameDuration + 0.05 * duration;
            m_fps = static_cast<float>(1 / m_averageFrameDuration);
        }
    }
}

void ysTimingSystem::Initialize() {
    m_frameNumber = 0;

    m_lastFrameTimestamp = GetTime();
    m_lastFrameDuration = 0;

    m_lastFrameClockstamp = GetClock();
    m_lastFrameClockTicks = 0;

    m_isPaused = false;

    m_averageFrameDuration = 0;
    m_fps = 0;
}

double ysTimingSystem::GetFrameDuration() {
    return m_lastFrameDuration / m_div;
}

uint64_t ysTimingSystem::GetFrameDuration_us() {
    return m_lastFrameDuration;
}
