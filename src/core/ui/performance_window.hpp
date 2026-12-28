#pragma once

#include <vector>

#include "core/engine.hpp"
#include "ui_window.hpp"
#include "core/profiling/profiler.hpp"

enum class TimeSpan
{
    LAST_5_SECS = 5,
    LAST_10_SECS = 10,
    LAST_30_SECS = 30,
    LAST_60_SECS = 60
};

class PerformanceWindow : public UIWindow
{
public:
    PerformanceWindow(Time* time) : time(time) {}
    void update() override;

private:
    bool isOpen = true;
    Time* time;
    Profiler* profiler = Profiler::get();

    // FPS graph
    static constexpr unsigned int MAX_SECONDS_RECORDED = 60;
    std::vector<float> fpsHistory;
    std::vector<float> timeHistory;
    float totalRecordedTime = 0.0f;
    TimeSpan selectedFpsRange = TimeSpan::LAST_30_SECS;

    // Profiler graph
    TimeSpan selectedProfilerRange = TimeSpan::LAST_30_SECS;
    std::vector<bool> selectedProfilerMethods;
};
