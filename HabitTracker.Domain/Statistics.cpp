#include "Statistics.h"

#include <algorithm>

namespace habit {

PeriodStats summarize(const Schedule& schedule, const std::set<DayNumber>& completions,
                      DayNumber from, DayNumber to, DayNumber today) {
    PeriodStats result;
    if (!isValidSchedule(schedule) || from > to) return result;
    const DayNumber end = std::min(to, today);
    for (std::int64_t rawDay = from; rawDay <= end; ++rawDay) {
        const auto day = static_cast<DayNumber>(rawDay);
        const bool done = completions.count(day) != 0;
        if (!isDue(schedule, day)) {
            if (done) ++result.outsideScheduleCompletions;
            continue;
        }
        ++result.due;
        if (done) ++result.completed;
        else if (day == today) ++result.pendingToday;
        else ++result.missed;
    }
    return result;
}

int currentStreak(const Schedule& schedule, const std::set<DayNumber>& completions,
                  DayNumber today) {
    if (!isValidSchedule(schedule) || today < schedule.start) return 0;
    int streak = 0;
    for (std::int64_t rawDay = today; rawDay >= schedule.start; --rawDay) {
        const auto day = static_cast<DayNumber>(rawDay);
        if (!isDue(schedule, day)) continue;
        if (day == today && completions.count(day) == 0) continue;
        if (completions.count(day) == 0) break;
        ++streak;
    }
    return streak;
}

int bestStreak(const Schedule& schedule, const std::set<DayNumber>& completions,
               DayNumber today) {
    if (!isValidSchedule(schedule) || today < schedule.start) return 0;
    int running = 0;
    int best = 0;
    for (std::int64_t rawDay = schedule.start; rawDay <= today; ++rawDay) {
        const auto day = static_cast<DayNumber>(rawDay);
        if (!isDue(schedule, day)) continue;
        if (completions.count(day) != 0) {
            ++running;
            best = std::max(best, running);
        } else {
            running = 0;
        }
    }
    return best;
}

} // namespace habit

