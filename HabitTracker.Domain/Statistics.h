#pragma once

#include "Schedule.h"

#include <set>

namespace habit {

struct PeriodStats {
    int due = 0;
    int completed = 0;
    int missed = 0;
    int pendingToday = 0;
    int outsideScheduleCompletions = 0;
};

PeriodStats summarize(
    const Schedule& schedule,
    const std::set<DayNumber>& completions,
    DayNumber from,
    DayNumber to,
    DayNumber today);

int currentStreak(
    const Schedule& schedule,
    const std::set<DayNumber>& completions,
    DayNumber today);

int bestStreak(
    const Schedule& schedule,
    const std::set<DayNumber>& completions,
    DayNumber today);

} // namespace habit

