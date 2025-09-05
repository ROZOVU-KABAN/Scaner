#include "Timer.h"

TimeTracker::TimeTracker()
     : start_(std::chrono::system_clock::now())
{
}

TimeTracker::~TimeTracker()
{
    auto end = std::chrono::system_clock::now();
    auto duration = end - start_;

    // Получаем разницу в секундах
    auto diff = std::chrono::duration_cast<std::chrono::seconds>(duration);

    // Вычисляем составляющие времени
    auto seconds = diff.count() % 60;
    auto minutes = (diff.count() / 60) % 60;
    auto hours = (diff.count() / 3600) % 24;

    std::wcout << L"\nWorkTime: "
        << std::setw(2) << std::setfill(L'0') << hours << L"::"
        << std::setw(2) << std::setfill(L'0') << minutes << L"::"
        << std::setw(2) << std::setfill(L'0') << seconds << L"\n\n\n";
}