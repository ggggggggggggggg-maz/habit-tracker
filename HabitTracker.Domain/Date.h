#pragma once

#include <cstdint>

namespace habit {

struct CivilDate {
    int year;
    unsigned month;
    unsigned day;
};

using DayNumber = std::int32_t;

bool isValidDate(CivilDate date) noexcept;
DayNumber toDayNumber(CivilDate date);
CivilDate fromDayNumber(DayNumber day) noexcept;
int isoWeekday(DayNumber day) noexcept; // Monday=1, Sunday=7

} // namespace habit

