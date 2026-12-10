#include "Date.h"

#include <stdexcept>

namespace habit {
namespace {

bool isLeap(int year) noexcept {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

unsigned daysInMonth(int year, unsigned month) noexcept {
    constexpr unsigned lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    return lengths[month - 1] + (month == 2 && isLeap(year) ? 1u : 0u);
}

// Howard Hinnant's civil calendar conversion, with 1970-01-01 as day zero.
DayNumber uncheckedToDayNumber(CivilDate date) noexcept {
    int year = date.year - (date.month <= 2);
    const int era = (year >= 0 ? year : year - 399) / 400;
    const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
    const unsigned adjustedMonth = date.month > 2 ? date.month - 3 : date.month + 9;
    const unsigned dayOfYear = (153 * adjustedMonth + 2) / 5 + date.day - 1;
    const unsigned yearOfEraDay = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return static_cast<DayNumber>(era * 146097 + static_cast<int>(yearOfEraDay) - 719468);
}

} // namespace

bool isValidDate(CivilDate date) noexcept {
    return date.year >= 1 && date.year <= 9999 && date.day >= 1 && date.day <= daysInMonth(date.year, date.month);
}

DayNumber toDayNumber(CivilDate date) {
    if (!isValidDate(date)) throw std::invalid_argument("invalid calendar date");
    return uncheckedToDayNumber(date);
}

CivilDate fromDayNumber(DayNumber day) noexcept {
    int shifted = static_cast<int>(day) + 719468;
    const int era = (shifted >= 0 ? shifted : shifted - 146096) / 146097;
    const unsigned dayOfEra = static_cast<unsigned>(shifted - era * 146097);
    const unsigned yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
    int year = static_cast<int>(yearOfEra) + era * 400;
    const unsigned dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    const unsigned monthPrime = (5 * dayOfYear + 2) / 153;
    const unsigned dayOfMonth = dayOfYear - (153 * monthPrime + 2) / 5 + 1;
    const unsigned month = monthPrime < 10 ? monthPrime + 3 : monthPrime - 9;
    year += month <= 2;
    return {year, month, dayOfMonth};
}

int isoWeekday(DayNumber day) noexcept {
    int offset = (static_cast<int>(day) + 3) % 7;
    if (offset < 0) offset += 7;
    return offset + 1;
}

} // namespace habit

