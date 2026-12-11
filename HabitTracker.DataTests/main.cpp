#include "../HabitTracker.Data/HabitRepository.h"
#include "../HabitTracker.Domain/Statistics.h"
#include <winsqlite3.h>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <thread>

using namespace habit;

int main() {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path() / (L"habittracker-test-" + std::to_wstring(suffix) + L".db");
    try {
        HabitRecord source;
        source.id = L"test-001";
        source.name = L"Чтение";
        source.description = L"20 минут";
        source.schedule = {Frequency::SelectedWeekdays, toDayNumber({2026, 12, 7}), 0b00000101, 1};
        {
            HabitRepository repo(path.wstring());
            repo.add(source);
            SettingsRecord settings;
            settings.timeZoneId = L"Russian Standard Time";
            settings.pastEditDays = 7;
            settings.startAtLogin = true;
            repo.saveSettings(settings);
            if (repo.listAll().size() != 1) throw std::runtime_error("insert failed");
        }
        {
            HabitRepository reopened(path.wstring());
            const auto settings = reopened.getSettings();
            if (settings.timeZoneId != L"Russian Standard Time" ||
                settings.pastEditDays != 7 || !settings.startAtLogin) {
                throw std::runtime_error("settings did not persist");
            }
            try {
                auto invalid = settings;
                invalid.pastEditDays = 14;
                reopened.saveSettings(invalid);
                throw std::runtime_error("invalid correction window was saved");
            } catch (const std::invalid_argument&) {
                // Validation must reject unsupported windows.
            }
            const auto items = reopened.listAll();
            if (items.size() != 1 || items[0].name != source.name || items[0].description != source.description) {
                throw std::runtime_error("Unicode data did not survive reopen");
            }
            if (!isDue(items[0].schedule, toDayNumber({2026, 12, 9}))) {
                throw std::runtime_error("schedule did not survive reopen");
            }
            reopened.setActive(source.id, false);
            if (reopened.listAll()[0].active) throw std::runtime_error("active flag did not persist");
            ReminderRecord reminder;
            reminder.id = L"reminder-001";
            reminder.habitId = source.id;
            reminder.hour = 9;
            reminder.minute = 30;
            reminder.enabled = true;
            reminder.snoozeMinutes = 10;
            reopened.saveReminder(reminder);
            const auto savedReminder = reopened.getReminder(source.id);
            if (!savedReminder || savedReminder->hour != 9 || savedReminder->minute != 30 ||
                reopened.listReminders().size() != 1) {
                throw std::runtime_error("reminder did not persist");
            }
            if (!reopened.markReminderFired(source.id, L"2026-12-11|09:30") ||
                reopened.markReminderFired(source.id, L"2026-12-11|09:30")) {
                throw std::runtime_error("reminder firing was not idempotent");
            }
            reopened.snoozeReminder(source.id, L"2026-12-11T09:40:00.000Z");
            if (reopened.getReminder(source.id)->snoozedUntilUtc.empty()) {
                throw std::runtime_error("reminder snooze was not saved");
            }
            reopened.clearReminderSnooze(source.id);
            if (!reopened.getReminder(source.id)->snoozedUntilUtc.empty()) {
                throw std::runtime_error("reminder snooze was not cleared");
            }
            const auto ninth = toDayNumber({2026, 12, 9});
            const auto eleventh = toDayNumber({2026, 12, 11});
            HabitRepository concurrent(path.wstring());
            std::exception_ptr firstError, secondError;
            std::thread first([&] {
                try { reopened.setCompleted(source.id, ninth, eleventh, 7, true); }
                catch (...) { firstError = std::current_exception(); }
            });
            std::thread second([&] {
                try { concurrent.setCompleted(source.id, ninth, eleventh, 7, true); }
                catch (...) { secondError = std::current_exception(); }
            });
            first.join();
            second.join();
            if (firstError) std::rethrow_exception(firstError);
            if (secondError) std::rethrow_exception(secondError);
            if (reopened.listCompletions(source.id).size() != 1) {
                throw std::runtime_error("concurrent completion was not idempotent");
            }
            auto expectInvalid = [&](DayNumber date, DayNumber today, int window) {
                try {
                    reopened.setCompleted(source.id, date, today, window, true);
                } catch (const std::invalid_argument&) {
                    return;
                }
                throw std::runtime_error("invalid completion date was accepted");
            };
            expectInvalid(toDayNumber({2026, 12, 8}), eleventh, 7); // Not scheduled.
            expectInvalid(toDayNumber({2026, 12, 14}), eleventh, 7); // Future.
            expectInvalid(ninth, eleventh, 0); // Default correction window.
            source.name = L"Чтение книг";
            source.schedule.frequency = Frequency::Daily;
            reopened.update(source);
            if (reopened.listAll()[0].name != source.name ||
                reopened.listCompletions(source.id).count(ninth) != 1) {
                throw std::runtime_error("editing lost habit data or completion history");
            }
            source.schedule.frequency = Frequency::SelectedWeekdays;
            source.schedule.weekdaysMask = 1; // Monday; the saved Wednesday mark is now outside the schedule.
            reopened.update(source);
            const auto outside = summarize(source.schedule,
                reopened.listCompletions(source.id), ninth, ninth, eleventh);
            if (outside.outsideScheduleCompletions != 1 || outside.due != 0) {
                throw std::runtime_error("edited schedule lost or counted an outside mark");
            }
            source.schedule.frequency = Frequency::Daily;
            reopened.update(source);
            reopened.setCompleted(source.id, ninth, eleventh, 7, false);
            if (!reopened.listCompletions(source.id).empty()) {
                throw std::runtime_error("completion removal failed");
            }
            reopened.setCompleted(source.id, ninth, eleventh, 7, true);
            reopened.markPendingDelete(source.id, L"2026-12-11T12:00:05.000Z");
            if (!reopened.listAll().empty() || reopened.listPendingDeletes().size() != 1) {
                throw std::runtime_error("pending deletion was not hidden");
            }
        }
        {
            HabitRepository reopened(path.wstring());
            if (reopened.listPendingDeletes().size() != 1 ||
                !reopened.undoPendingDelete(source.id, L"2026-12-11T12:00:03.000Z") ||
                reopened.listAll().size() != 1 ||
                reopened.listCompletions(source.id).size() != 1) {
                throw std::runtime_error("undo after restart did not restore habit and history");
            }
            reopened.markPendingDelete(source.id, L"2026-12-11T12:00:05.000Z");
            reopened.purgeExpiredDeletes(L"2026-12-11T12:00:04.000Z");
            if (reopened.listPendingDeletes().size() != 1) {
                throw std::runtime_error("habit was deleted before undo window expired");
            }
            if (reopened.undoPendingDelete(source.id, L"2026-12-11T12:00:06.000Z")) {
                throw std::runtime_error("expired deletion was restored");
            }
            reopened.purgeExpiredDeletes(L"2026-12-11T12:00:06.000Z");
            if (!reopened.listPendingDeletes().empty() || !reopened.listAll().empty() ||
                !reopened.listCompletions(source.id).empty() || reopened.getReminder(source.id)) {
                throw std::runtime_error("expired deletion did not cascade");
            }
            HabitRecord first = source;
            first.id = L"sort-001";
            first.name = L"Первое";
            HabitRecord second = source;
            second.id = L"sort-002";
            second.name = L"Второе";
            reopened.add(first);
            reopened.add(second);
            if (!reopened.move(second.id, -1) || reopened.listAll()[0].id != second.id ||
                reopened.move(second.id, -1)) {
                throw std::runtime_error("reordering failed");
            }
        }
        {
            HabitRepository reopened(path.wstring());
            if (reopened.listAll()[0].id != L"sort-002") {
                throw std::runtime_error("reordering did not persist");
            }
        }
        {
            sqlite3* legacy = nullptr;
            if (sqlite3_open16(path.c_str(), &legacy) != SQLITE_OK) {
                throw std::runtime_error("legacy database open failed");
            }
            const int status = sqlite3_exec(legacy,
                "DROP TABLE settings; PRAGMA user_version=3;", nullptr, nullptr, nullptr);
            sqlite3_close(legacy);
            if (status != SQLITE_OK) throw std::runtime_error("legacy database setup failed");
            HabitRepository upgraded(path.wstring());
            const auto defaults = upgraded.getSettings();
            if (!defaults.timeZoneId.empty() || defaults.pastEditDays != 0 ||
                upgraded.listAll()[0].id != L"sort-002") {
                throw std::runtime_error("version 3 to 4 migration lost data");
            }
        }
        const auto legacyPath = std::filesystem::temp_directory_path() /
            (L"habittracker-legacy-" + std::to_wstring(suffix) + L".db");
        {
            sqlite3* legacy = nullptr;
            if (sqlite3_open16(legacyPath.c_str(), &legacy) != SQLITE_OK)
                throw std::runtime_error("version 5 database open failed");
            const int status = sqlite3_exec(legacy,
                "CREATE TABLE habits (id TEXT PRIMARY KEY,name TEXT NOT NULL,description TEXT NOT NULL,"
                "frequency_type INTEGER NOT NULL,weekdays_mask INTEGER NOT NULL,interval_days INTEGER NOT NULL,"
                "start_date TEXT NOT NULL,color TEXT NOT NULL,is_active INTEGER NOT NULL,sort_order INTEGER NOT NULL,"
                "created_at_utc TEXT NOT NULL,updated_at_utc TEXT,pending_delete_until_utc TEXT);"
                "CREATE TABLE completions (id TEXT PRIMARY KEY,habit_id TEXT REFERENCES habits(id) ON DELETE CASCADE,"
                "local_date TEXT NOT NULL,created_at_utc TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),UNIQUE(habit_id,local_date));"
                "CREATE TABLE reminders (id TEXT PRIMARY KEY,habit_id TEXT UNIQUE REFERENCES habits(id) ON DELETE CASCADE,"
                "local_time TEXT NOT NULL,enabled INTEGER NOT NULL,snooze_minutes INTEGER NOT NULL,"
                "snoozed_until_utc TEXT,last_fired_key TEXT);"
                "INSERT INTO habits VALUES('legacy-001','Legacy','description',1,5,1,'2026-12-07',"
                "'#4F46E5',1,0,'2026-12-07T00:00:00Z',NULL,NULL);"
                "INSERT INTO completions VALUES('legacy-mark','legacy-001','2026-12-09','2026-12-09T00:00:00Z');"
                "INSERT INTO reminders VALUES('legacy-reminder','legacy-001','09:30',1,10,NULL,NULL);"
                "PRAGMA user_version=5;", nullptr, nullptr, nullptr);
            sqlite3_close(legacy);
            if (status != SQLITE_OK) throw std::runtime_error("version 5 fixture failed");
        }
        {
            HabitRepository migrated(legacyPath.wstring());
            const auto items = migrated.listAll();
            if (items.size() != 1 || items[0].schedule.frequency != Frequency::SelectedWeekdays ||
                migrated.listCompletions(L"legacy-001").size() != 1 ||
                !migrated.getReminder(L"legacy-001")) {
                throw std::runtime_error("version 5 to 6 migration lost related data");
            }
            migrated.setCompleted(L"legacy-001", toDayNumber({2026, 12, 7}),
                toDayNumber({2026, 12, 9}), 7, true);
            HabitRecord added = items[0];
            added.id = L"legacy-added";
            added.name = L"Added after migration";
            migrated.add(added);
            if (migrated.listAll().size() != 2)
                throw std::runtime_error("new habit failed after migration");
        }
        {
            sqlite3* check = nullptr;
            if (sqlite3_open16(legacyPath.c_str(), &check) != SQLITE_OK)
                throw std::runtime_error("migrated database reopen failed");
            sqlite3_stmt* statement = nullptr;
            sqlite3_prepare_v2(check, "SELECT frequency_type FROM habits WHERE id='legacy-001';",
                -1, &statement, nullptr);
            const bool converted = sqlite3_step(statement) == SQLITE_ROW &&
                std::string(reinterpret_cast<const char*>(sqlite3_column_text(statement, 0))) == "weekday";
            sqlite3_finalize(statement);
            sqlite3_close(check);
            if (!converted) throw std::runtime_error("frequency was not converted to text");
        }
        std::filesystem::remove(path);
        std::filesystem::remove(path.wstring() + L"-wal");
        std::filesystem::remove(path.wstring() + L"-shm");
        std::filesystem::remove(legacyPath);
        std::filesystem::remove(legacyPath.wstring() + L"-wal");
        std::filesystem::remove(legacyPath.wstring() + L"-shm");
        std::cout << "PASS: SQLite habits, completions, editing and undoable deletion\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}

