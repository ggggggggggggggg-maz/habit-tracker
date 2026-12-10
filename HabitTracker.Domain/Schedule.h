#pragma once

#include "Date.h"

#include <cstdint>

namespace habit {

enum class Frequency { Daily, SelectedWeekdays, Interval };

struct Schedule {
    Frequency frequency = Frequency::Daily;
    DayNumber start = 0;
    std::uint8_t weekdaysMask = 0; // bit 0 = Monday, bit 6 = Sunday
    int intervalDays = 1;
};

bool isValidSchedule(const Schedule& schedule) noexcept;
bool isDue(const Schedule& schedule, DayNumber day) noexcept;

} // namespace habit

