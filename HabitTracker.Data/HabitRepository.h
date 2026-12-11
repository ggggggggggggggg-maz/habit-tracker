#pragma once

#include "../HabitTracker.Domain/Schedule.h"

#include <string>
#include <set>
#include <optional>
#include <vector>

struct sqlite3;

namespace habit {

struct HabitRecord {
    std::wstring id;
    std::wstring name;
    std::wstring description;
    std::wstring color = L"#4F46E5";
    Schedule schedule;
    bool active = true;
    int sortOrder = 0;
};

struct PendingDelete {
    std::wstring id;
    std::wstring name;
    std::wstring untilUtc;
};

struct SettingsRecord {
    std::wstring timeZoneId;
    int pastEditDays = 0;
    bool startAtLogin = false;
};

struct ReminderRecord {
    std::wstring id;
    std::wstring habitId;
    int hour = 9;
    int minute = 0;
    bool enabled = false;
    int snoozeMinutes = 10;
    std::wstring snoozedUntilUtc;
    std::wstring lastFiredKey;
};

class HabitRepository final {
public:
    explicit HabitRepository(const std::wstring& databasePath);
    ~HabitRepository();
    HabitRepository(const HabitRepository&) = delete;
    HabitRepository& operator=(const HabitRepository&) = delete;

    void add(const HabitRecord& habit);
    void update(const HabitRecord& habit);
    std::vector<HabitRecord> listAll() const;
    void setActive(const std::wstring& id, bool active);
    bool move(const std::wstring& id, int direction);
    std::set<DayNumber> listCompletions(const std::wstring& habitId) const;
    void setCompleted(const std::wstring& habitId, DayNumber date, DayNumber today,
                      int pastEditDays, bool completed);
    void markPendingDelete(const std::wstring& habitId, const std::wstring& untilUtc);
    bool undoPendingDelete(const std::wstring& habitId, const std::wstring& nowUtc);
    void purgeExpiredDeletes(const std::wstring& nowUtc);
    std::vector<PendingDelete> listPendingDeletes() const;
    SettingsRecord getSettings() const;
    void saveSettings(const SettingsRecord& settings);
    std::wstring getSettingValue(const std::wstring& key, const std::wstring& fallback) const;
    void setSettingValue(const std::wstring& key, const std::wstring& value);
    std::optional<ReminderRecord> getReminder(const std::wstring& habitId) const;
    std::vector<ReminderRecord> listReminders() const;
    void saveReminder(const ReminderRecord& reminder);
    bool markReminderFired(const std::wstring& habitId, const std::wstring& eventKey);
    void snoozeReminder(const std::wstring& habitId, const std::wstring& untilUtc);
    void clearReminderSnooze(const std::wstring& habitId);

private:
    sqlite3* db_ = nullptr;
    void initialize();
};

} // namespace habit

