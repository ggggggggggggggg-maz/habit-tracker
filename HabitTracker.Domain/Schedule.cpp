#include "Schedule.h"

namespace habit {

bool isValidSchedule(const Schedule& schedule) noexcept {
    if (schedule.frequency == Frequency::Daily) return true;
    if (schedule.frequency == Frequency::SelectedWeekdays) {
        return schedule.weekdaysMask != 0 && (schedule.weekdaysMask & 0x80) == 0;
    }
    return schedule.frequency == Frequency::Interval && schedule.intervalDays >= 1;
}

bool isDue(const Schedule& schedule, DayNumber day) noexcept {
    if (!isValidSchedule(schedule) || day < schedule.start) return false;
    switch (schedule.frequency) {
    case Frequency::Daily:
        return true;
    case Frequency::SelectedWeekdays:
        return (schedule.weekdaysMask & (1u << (isoWeekday(day) - 1))) != 0;
    case Frequency::Interval:
        return (static_cast<std::int64_t>(day) - schedule.start) % schedule.intervalDays == 0;
    }
    return false;
}

} // namespace habit

