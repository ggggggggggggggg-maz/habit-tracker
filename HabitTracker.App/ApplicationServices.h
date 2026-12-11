#pragma once

#include "../HabitTracker.Data/HabitRepository.h"
#include "../HabitTracker.Domain/Statistics.h"

namespace habit {

// Application boundary used by forms. Persistence and calendar rules stay in their own libraries.
class ApplicationServices final {
public:
    explicit ApplicationServices(HabitRepository& repository) : repository_(repository) {}

    SettingsRecord getSettings() const { return repository_.getSettings(); }
    void saveSettings(const SettingsRecord& value) { repository_.saveSettings(value); }
    std::wstring getSetting(const std::wstring& key, const std::wstring& fallback) const {
        return repository_.getSettingValue(key, fallback);
    }
    void setSetting(const std::wstring& key, const std::wstring& value) {
        repository_.setSettingValue(key, value);
    }
    std::vector<HabitRecord> listAll() const { return repository_.listAll(); }
    void add(const HabitRecord& value) { repository_.add(value); }
    void update(const HabitRecord& value) { repository_.update(value); }
    void setActive(const std::wstring& id, bool active) { repository_.setActive(id, active); }
    bool move(const std::wstring& id, int direction) { return repository_.move(id, direction); }
    std::set<DayNumber> listCompletions(const std::wstring& id) const {
        return repository_.listCompletions(id);
    }
    void setCompleted(const std::wstring& id, DayNumber date, DayNumber today,
        int pastEditDays, bool completed) {
        repository_.setCompleted(id, date, today, pastEditDays, completed);
    }
    void markPendingDelete(const std::wstring& id, const std::wstring& until) {
        repository_.markPendingDelete(id, until);
    }
    bool undoPendingDelete(const std::wstring& id, const std::wstring& now) {
        return repository_.undoPendingDelete(id, now);
    }
    void purgeExpiredDeletes(const std::wstring& now) { repository_.purgeExpiredDeletes(now); }
    std::vector<PendingDelete> listPendingDeletes() const { return repository_.listPendingDeletes(); }
    std::optional<ReminderRecord> getReminder(const std::wstring& id) const {
        return repository_.getReminder(id);
    }
    void saveReminder(const ReminderRecord& value) { repository_.saveReminder(value); }

    bool isDue(const Schedule& schedule, DayNumber day) const { return habit::isDue(schedule, day); }
    PeriodStats summarize(const Schedule& schedule, const std::set<DayNumber>& completions,
        DayNumber first, DayNumber last, DayNumber today) const {
        return habit::summarize(schedule, completions, first, last, today);
    }
    int currentStreak(const Schedule& schedule, const std::set<DayNumber>& completions,
        DayNumber today) const { return habit::currentStreak(schedule, completions, today); }
    int bestStreak(const Schedule& schedule, const std::set<DayNumber>& completions,
        DayNumber today) const { return habit::bestStreak(schedule, completions, today); }

private:
    HabitRepository& repository_;
};

} // namespace habit
