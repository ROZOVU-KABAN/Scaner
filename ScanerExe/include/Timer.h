#pragma once
#include "pch.h"


class TimeTracker {
public:
    TimeTracker();

    ~TimeTracker();

    TimeTracker(const TimeTracker&)              = delete;
    TimeTracker& operator=(const TimeTracker&)   = delete;
    TimeTracker(TimeTracker&&)                   = default;
    TimeTracker& operator=(TimeTracker&&)        = default;

private:
    std::chrono::system_clock::time_point start_;
};