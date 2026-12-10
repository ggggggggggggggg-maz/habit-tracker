#include "HabitRepository.h"

#include <winsqlite3.h>
#include <objbase.h>

#include <cwchar>
#include <algorithm>
#include <stdexcept>
#include <utility>

#pragma comment(lib, "Ole32.lib")

namespace habit {
namespace {

class Statement final {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt_, nullptr) != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db_));
        }
    }
    ~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    sqlite3_stmt* get() const noexcept { return stmt_; }
private:
    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};

void execute(sqlite3* db, const char* sql) {
    char* error = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &error) != SQLITE_OK) {
        const std::string message = error ? error : "SQLite operation failed";
        sqlite3_free(error);
        throw std::runtime_error(message);
    }
}

void bindText(sqlite3_stmt* stmt, int index, const std::wstring& value) {
    if (sqlite3_bind_text16(stmt, index, value.data(), static_cast<int>(value.size() * sizeof(wchar_t)), SQLITE_TRANSIENT) != SQLITE_OK) {
        throw std::runtime_error("SQLite text binding failed");
    }
}

std::wstring columnText(sqlite3_stmt* stmt, int index) {
    const void* value = sqlite3_column_text16(stmt, index);
    if (!value) return {};
    const auto length = static_cast<std::size_t>(sqlite3_column_bytes16(stmt, index) / sizeof(wchar_t));
    return std::wstring(static_cast<const wchar_t*>(value), length);
}

std::wstring formatDate(DayNumber day) {
    const auto civil = fromDayNumber(day);
    wchar_t buffer[16] = {};
    swprintf_s(buffer, L"%04d-%02u-%02u", civil.year, civil.month, civil.day);
    return buffer;
}

DayNumber parseDate(const std::wstring& text) {
    int year = 0;
    unsigned month = 0;
    unsigned day = 0;
    if (swscanf_s(text.c_str(), L"%d-%u-%u", &year, &month, &day) != 3) {
        throw std::runtime_error("invalid stored date");
    }
    return toDayNumber({year, month, day});
}

int frequencyValue(Frequency frequency) {
    switch (frequency) {
    case Frequency::Daily: return 0;
    case Frequency::SelectedWeekdays: return 1;
    case Frequency::Interval: return 2;
    }
    throw std::invalid_argument("invalid frequency");
}

Frequency readFrequency(int value) {
    switch (value) {
    case 0: return Frequency::Daily;
    case 1: return Frequency::SelectedWeekdays;
    case 2: return Frequency::Interval;
    default: throw std::runtime_error("invalid stored frequency");
    }
}

std::wstring newId() {
    GUID value = {};
    if (CoCreateGuid(&value) != S_OK) throw std::runtime_error("UUID generation failed");
    wchar_t result[37] = {};
    swprintf_s(result, L"%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        value.Data1, value.Data2, value.Data3, value.Data4[0], value.Data4[1],
        value.Data4[2], value.Data4[3], value.Data4[4], value.Data4[5], value.Data4[6], value.Data4[7]);
    return result;
}

void validateHabit(const HabitRecord& habit) {
    if (habit.id.empty() || habit.name.empty() || habit.name.size() > 100 ||
        habit.name.find_first_not_of(L" \t\r\n") == std::wstring::npos ||
        !isValidSchedule(habit.schedule)) {
        throw std::invalid_argument("invalid habit");
    }
}

void bindHabit(sqlite3_stmt* stmt, const HabitRecord& habit, int first) {
    bindText(stmt, first, habit.name);
    bindText(stmt, first + 1, habit.description);
    sqlite3_bind_int(stmt, first + 2, frequencyValue(habit.schedule.frequency));
    sqlite3_bind_int(stmt, first + 3, habit.schedule.weekdaysMask);
    sqlite3_bind_int(stmt, first + 4, habit.schedule.intervalDays);
    bindText(stmt, first + 5, formatDate(habit.schedule.start));
    bindText(stmt, first + 6, habit.color);
    sqlite3_bind_int(stmt, first + 7, habit.active ? 1 : 0);
    sqlite3_bind_int(stmt, first + 8, habit.sortOrder);
}

} // namespace

HabitRepository::HabitRepository(const std::wstring& databasePath) {
    if (sqlite3_open16(databasePath.c_str(), &db_) != SQLITE_OK) {
        const std::string message = db_ ? sqlite3_errmsg(db_) : "SQLite open failed";
        if (db_) sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error(message);
    }
    sqlite3_busy_timeout(db_, 5000);
    try { initialize(); }
    catch (...) { sqlite3_close(db_); db_ = nullptr; throw; }
}

HabitRepository::~HabitRepository() {
    if (db_) sqlite3_close(db_);
}

void HabitRepository::initialize() {
    execute(db_, "PRAGMA foreign_keys=ON;");
    execute(db_, "PRAGMA journal_mode=WAL;");
    int currentVersion = 0;
    {
        Statement version(db_, "PRAGMA user_version;");
        if (sqlite3_step(version.get()) != SQLITE_ROW || sqlite3_column_int(version.get(), 0) > 4) {
            throw std::runtime_error("unsupported database version");
        }
        currentVersion = sqlite3_column_int(version.get(), 0);
    }
    execute(db_, "BEGIN IMMEDIATE;");
    try {
    execute(db_, "CREATE TABLE IF NOT EXISTS habits ("
                 "id TEXT PRIMARY KEY,"
                 "name TEXT NOT NULL CHECK(length(trim(name)) BETWEEN 1 AND 100),"
                 "description TEXT NOT NULL DEFAULT '',"
                 "frequency_type INTEGER NOT NULL CHECK(frequency_type IN (0,1,2)),"
                 "weekdays_mask INTEGER NOT NULL DEFAULT 0,"
                 "interval_days INTEGER NOT NULL DEFAULT 1 CHECK(interval_days >= 1),"
                 "start_date TEXT NOT NULL,"
                 "color TEXT NOT NULL DEFAULT '#4F46E5',"
                 "is_active INTEGER NOT NULL DEFAULT 1 CHECK(is_active IN (0,1)),"
                 "sort_order INTEGER NOT NULL DEFAULT 0,"
                 "created_at_utc TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')));"
    );
    execute(db_, "CREATE TABLE IF NOT EXISTS completions ("
                 "id TEXT PRIMARY KEY,"
                 "habit_id TEXT NOT NULL REFERENCES habits(id) ON DELETE CASCADE,"
                 "local_date TEXT NOT NULL,"
                 "created_at_utc TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),"
                 "UNIQUE(habit_id,local_date));");
    if (currentVersion < 3) {
        execute(db_, "ALTER TABLE habits ADD COLUMN updated_at_utc TEXT NULL;");
        execute(db_, "ALTER TABLE habits ADD COLUMN pending_delete_until_utc TEXT NULL;");
    }
    execute(db_, "CREATE TABLE IF NOT EXISTS settings ("
                 "key TEXT PRIMARY KEY, value TEXT NOT NULL);");
    execute(db_, "INSERT OR IGNORE INTO settings(key,value) VALUES"
                 "('timezone_windows_id',''),('past_edit_days','0'),('start_at_login','0');");
    execute(db_, "PRAGMA user_version=4;");
    execute(db_, "COMMIT;");
    } catch (...) {
        execute(db_, "ROLLBACK;");
        throw;
    }
}

void HabitRepository::add(const HabitRecord& habit) {
    validateHabit(habit);
    Statement statement(db_, "INSERT INTO habits (id,name,description,frequency_type,weekdays_mask,interval_days,start_date,color,is_active,sort_order) VALUES (?,?,?,?,?,?,?,?,?,?);");
    auto* stmt = statement.get();
    bindText(stmt, 1, habit.id);
    bindHabit(stmt, habit, 2);
    if (sqlite3_step(stmt) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
}

void HabitRepository::update(const HabitRecord& habit) {
    validateHabit(habit);
    Statement statement(db_, "UPDATE habits SET name=?,description=?,frequency_type=?,weekdays_mask=?,"
        "interval_days=?,start_date=?,color=?,is_active=?,sort_order=?,"
        "updated_at_utc=strftime('%Y-%m-%dT%H:%M:%fZ','now') "
        "WHERE id=? AND pending_delete_until_utc IS NULL;");
    auto* stmt = statement.get();
    bindHabit(stmt, habit, 1);
    bindText(stmt, 10, habit.id);
    if (sqlite3_step(stmt) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
    if (sqlite3_changes(db_) != 1) throw std::invalid_argument("habit not found");
}

std::vector<HabitRecord> HabitRepository::listAll() const {
    Statement statement(db_, "SELECT id,name,description,frequency_type,weekdays_mask,interval_days,start_date,color,is_active,sort_order "
        "FROM habits WHERE pending_delete_until_utc IS NULL ORDER BY sort_order,created_at_utc,id;");
    std::vector<HabitRecord> result;
    while (true) {
        const int status = sqlite3_step(statement.get());
        if (status == SQLITE_DONE) break;
        if (status != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db_));
        auto* stmt = statement.get();
        HabitRecord habit;
        habit.id = columnText(stmt, 0);
        habit.name = columnText(stmt, 1);
        habit.description = columnText(stmt, 2);
        habit.schedule.frequency = readFrequency(sqlite3_column_int(stmt, 3));
        habit.schedule.weekdaysMask = static_cast<std::uint8_t>(sqlite3_column_int(stmt, 4));
        habit.schedule.intervalDays = sqlite3_column_int(stmt, 5);
        habit.schedule.start = parseDate(columnText(stmt, 6));
        habit.color = columnText(stmt, 7);
        habit.active = sqlite3_column_int(stmt, 8) != 0;
        habit.sortOrder = sqlite3_column_int(stmt, 9);
        result.push_back(std::move(habit));
    }
    return result;
}

void HabitRepository::setActive(const std::wstring& id, bool active) {
    Statement statement(db_, "UPDATE habits SET is_active=?,"
        "updated_at_utc=strftime('%Y-%m-%dT%H:%M:%fZ','now') "
        "WHERE id=? AND pending_delete_until_utc IS NULL;");
    sqlite3_bind_int(statement.get(), 1, active ? 1 : 0);
    bindText(statement.get(), 2, id);
    if (sqlite3_step(statement.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
}

bool HabitRepository::move(const std::wstring& id, int direction) {
    if (direction != -1 && direction != 1) throw std::invalid_argument("invalid move direction");
    execute(db_, "BEGIN IMMEDIATE;");
    try {
        std::vector<std::wstring> ids;
        {
            Statement list(db_, "SELECT id FROM habits WHERE pending_delete_until_utc IS NULL "
                "ORDER BY sort_order,created_at_utc,id;");
            while (true) {
                const int status = sqlite3_step(list.get());
                if (status == SQLITE_DONE) break;
                if (status != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db_));
                ids.push_back(columnText(list.get(), 0));
            }
        }
        const auto found = std::find(ids.begin(), ids.end(), id);
        if (found == ids.end()) throw std::invalid_argument("habit not found");
        const auto position = std::distance(ids.begin(), found);
        const auto neighbor = position + direction;
        if (neighbor < 0 || neighbor >= static_cast<std::ptrdiff_t>(ids.size())) {
            execute(db_, "COMMIT;");
            return false;
        }
        std::iter_swap(ids.begin() + position, ids.begin() + neighbor);
        Statement update(db_, "UPDATE habits SET sort_order=? WHERE id=?;");
        for (std::size_t index = 0; index < ids.size(); ++index) {
            sqlite3_reset(update.get());
            sqlite3_clear_bindings(update.get());
            sqlite3_bind_int(update.get(), 1, static_cast<int>(index));
            bindText(update.get(), 2, ids[index]);
            if (sqlite3_step(update.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
        }
        execute(db_, "COMMIT;");
        return true;
    } catch (...) {
        execute(db_, "ROLLBACK;");
        throw;
    }
}

std::set<DayNumber> HabitRepository::listCompletions(const std::wstring& habitId) const {
    Statement statement(db_, "SELECT local_date FROM completions WHERE habit_id=? ORDER BY local_date;");
    bindText(statement.get(), 1, habitId);
    std::set<DayNumber> result;
    while (true) {
        const int status = sqlite3_step(statement.get());
        if (status == SQLITE_DONE) break;
        if (status != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db_));
        result.insert(parseDate(columnText(statement.get(), 0)));
    }
    return result;
}

void HabitRepository::setCompleted(const std::wstring& habitId, DayNumber date,
                                   DayNumber today, int pastEditDays, bool completed) {
    if (pastEditDays != 0 && pastEditDays != 7 && pastEditDays != 30) {
        throw std::invalid_argument("invalid correction window");
    }
    if (date > today || date < today - pastEditDays) {
        throw std::invalid_argument("date is outside the correction window");
    }
    execute(db_, "BEGIN IMMEDIATE;");
    try {
        Statement find(db_, "SELECT frequency_type,weekdays_mask,interval_days,start_date "
            "FROM habits WHERE id=? AND pending_delete_until_utc IS NULL;");
        bindText(find.get(), 1, habitId);
        if (sqlite3_step(find.get()) != SQLITE_ROW) throw std::invalid_argument("habit not found");
        Schedule schedule;
        schedule.frequency = readFrequency(sqlite3_column_int(find.get(), 0));
        schedule.weekdaysMask = static_cast<std::uint8_t>(sqlite3_column_int(find.get(), 1));
        schedule.intervalDays = sqlite3_column_int(find.get(), 2);
        schedule.start = parseDate(columnText(find.get(), 3));
        if (completed) {
            if (!isDue(schedule, date)) throw std::invalid_argument("habit is not due on this date");
            Statement insert(db_, "INSERT INTO completions(id,habit_id,local_date) VALUES(?,?,?) "
                                  "ON CONFLICT(habit_id,local_date) DO NOTHING;");
            bindText(insert.get(), 1, newId());
            bindText(insert.get(), 2, habitId);
            bindText(insert.get(), 3, formatDate(date));
            if (sqlite3_step(insert.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
        } else {
            Statement remove(db_, "DELETE FROM completions WHERE habit_id=? AND local_date=?;");
            bindText(remove.get(), 1, habitId);
            bindText(remove.get(), 2, formatDate(date));
            if (sqlite3_step(remove.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
        }
        execute(db_, "COMMIT;");
    } catch (...) {
        execute(db_, "ROLLBACK;");
        throw;
    }
}

void HabitRepository::markPendingDelete(const std::wstring& habitId, const std::wstring& untilUtc) {
    Statement statement(db_, "UPDATE habits SET pending_delete_until_utc=? "
        "WHERE id=? AND pending_delete_until_utc IS NULL;");
    bindText(statement.get(), 1, untilUtc);
    bindText(statement.get(), 2, habitId);
    if (sqlite3_step(statement.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
    if (sqlite3_changes(db_) != 1) throw std::invalid_argument("habit not found or already pending delete");
}

bool HabitRepository::undoPendingDelete(const std::wstring& habitId, const std::wstring& nowUtc) {
    Statement statement(db_, "UPDATE habits SET pending_delete_until_utc=NULL "
        "WHERE id=? AND pending_delete_until_utc>?;");
    bindText(statement.get(), 1, habitId);
    bindText(statement.get(), 2, nowUtc);
    if (sqlite3_step(statement.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
    return sqlite3_changes(db_) == 1;
}

void HabitRepository::purgeExpiredDeletes(const std::wstring& nowUtc) {
    execute(db_, "BEGIN IMMEDIATE;");
    try {
        Statement statement(db_, "DELETE FROM habits WHERE pending_delete_until_utc IS NOT NULL "
            "AND pending_delete_until_utc<=?;");
        bindText(statement.get(), 1, nowUtc);
        if (sqlite3_step(statement.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
        execute(db_, "COMMIT;");
    } catch (...) {
        execute(db_, "ROLLBACK;");
        throw;
    }
}

std::vector<PendingDelete> HabitRepository::listPendingDeletes() const {
    Statement statement(db_, "SELECT id,name,pending_delete_until_utc FROM habits "
        "WHERE pending_delete_until_utc IS NOT NULL ORDER BY pending_delete_until_utc DESC;");
    std::vector<PendingDelete> result;
    while (true) {
        const int status = sqlite3_step(statement.get());
        if (status == SQLITE_DONE) break;
        if (status != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db_));
        result.push_back({columnText(statement.get(), 0), columnText(statement.get(), 1),
            columnText(statement.get(), 2)});
    }
    return result;
}

SettingsRecord HabitRepository::getSettings() const {
    SettingsRecord result;
    Statement statement(db_, "SELECT key,value FROM settings;");
    while (true) {
        const int status = sqlite3_step(statement.get());
        if (status == SQLITE_DONE) break;
        if (status != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db_));
        const auto key = columnText(statement.get(), 0);
        const auto value = columnText(statement.get(), 1);
        if (key == L"timezone_windows_id") result.timeZoneId = value;
        else if (key == L"past_edit_days") result.pastEditDays = std::stoi(value);
        else if (key == L"start_at_login") result.startAtLogin = value == L"1";
    }
    return result;
}

void HabitRepository::saveSettings(const SettingsRecord& settings) {
    if (settings.timeZoneId.empty() || settings.timeZoneId.size() > 200 ||
        (settings.pastEditDays != 0 && settings.pastEditDays != 7 &&
         settings.pastEditDays != 30)) {
        throw std::invalid_argument("invalid settings");
    }
    execute(db_, "BEGIN IMMEDIATE;");
    try {
        Statement statement(db_, "INSERT INTO settings(key,value) VALUES(?,?) "
            "ON CONFLICT(key) DO UPDATE SET value=excluded.value;");
        const std::pair<std::wstring, std::wstring> values[] = {
            {L"timezone_windows_id", settings.timeZoneId},
            {L"past_edit_days", std::to_wstring(settings.pastEditDays)},
            {L"start_at_login", settings.startAtLogin ? L"1" : L"0"}
        };
        for (const auto& pair : values) {
            sqlite3_reset(statement.get());
            sqlite3_clear_bindings(statement.get());
            bindText(statement.get(), 1, pair.first);
            bindText(statement.get(), 2, pair.second);
            if (sqlite3_step(statement.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
        }
        execute(db_, "COMMIT;");
    } catch (...) {
        execute(db_, "ROLLBACK;");
        throw;
    }
}

} // namespace habit

