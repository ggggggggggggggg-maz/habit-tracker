#include "../HabitTracker.Domain/Date.h"
#include "../HabitTracker.Domain/Schedule.h"
#include "../HabitTracker.Domain/Statistics.h"

#include <iostream>
#include <set>
#include <stdexcept>

using namespace habit;

namespace {

int checks = 0;

void expect(bool condition, const char* message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}

DayNumber day(int year, unsigned month, unsigned date) {
    return toDayNumber({year, month, date});
}

void testCalendar() {
    expect(isValidDate({2024, 2, 29}), "leap day should be valid");
    expect(!isValidDate({2025, 2, 29}), "non-leap February 29 should be invalid");
    expect(day(1970, 1, 1) == 0, "epoch mismatch");
    expect(isoWeekday(day(2026, 12, 10)) == 4, "Thursday weekday mismatch");
    const auto original = CivilDate{2000, 2, 29};
    const auto restored = fromDayNumber(toDayNumber(original));
    expect(restored.year == original.year && restored.month == original.month && restored.day == original.day,
           "calendar round trip failed");
}

void testSchedules() {
    const DayNumber start = day(2026, 12, 7); // Monday
    Schedule daily{Frequency::Daily, start, 0, 1};
    expect(!isDue(daily, start - 1), "day before start should not be due");
    expect(isDue(daily, start), "start day should be due");
    expect(isDue(daily, start + 1), "next daily day should be due");

    Schedule selected{Frequency::SelectedWeekdays, start, 0b00000101, 1}; // Mon + Wed
    expect(isDue(selected, start), "Monday should be due");
    expect(!isDue(selected, start + 1), "Tuesday should not be due");
    expect(isDue(selected, start + 2), "Wednesday should be due");
    expect(!isValidSchedule({Frequency::SelectedWeekdays, start, 0, 1}), "empty weekdays should be invalid");

    Schedule interval{Frequency::Interval, day(2026, 12, 31), 0, 3};
    expect(isDue(interval, day(2026, 12, 31)), "interval start should be due");
    expect(!isDue(interval, day(2027, 1, 1)), "interval should skip next day");
    expect(isDue(interval, day(2027, 1, 3)), "interval should cross year boundary");
    expect(!isValidSchedule({Frequency::Interval, start, 0, 0}), "zero interval should be invalid");
}

void testStatistics() {
    const DayNumber start = day(2026, 12, 7);
    Schedule selected{Frequency::SelectedWeekdays, start, 0b00000101, 1};
    std::set<DayNumber> done{start, start + 2, start + 1}; // Tuesday mark survives a schedule edit.
    const auto summary = summarize(selected, done, start, start + 3, start + 3);
    expect(summary.due == 2, "due count mismatch");
    expect(summary.completed == 2, "completion count mismatch");
    expect(summary.missed == 0, "unexpected missed day");
    expect(summary.outsideScheduleCompletions == 1, "off-schedule history should remain visible");
    expect(currentStreak(selected, done, start + 3) == 2, "non-due Thursday should preserve streak");
    expect(bestStreak(selected, done, start + 3) == 2, "best streak mismatch");

    Schedule daily{Frequency::Daily, start, 0, 1};
    std::set<DayNumber> early{start, start + 1, start + 2};
    expect(currentStreak(daily, early, start + 3) == 3, "pending today should preserve streak");
    expect(currentStreak(daily, early, start + 4) == 0, "missed yesterday should reset current streak");
    expect(bestStreak(daily, early, start + 4) == 3, "best streak should survive a later miss");
    const auto week = summarize(daily, early, start, start + 6, start + 3);
    expect(week.due == 4 && week.completed == 3 && week.pendingToday == 1 && week.missed == 0,
           "current day must be pending, not missed");
}

} // namespace

int main() {
    try {
        testCalendar();
        testSchedules();
        testStatistics();
        std::cout << "PASS: " << checks << " domain checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}

