#include "HabitRepository.h"

#include <winsqlite3.h>

#include <cwchar>
#include <stdexcept>
#include <utility>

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

} // namespace

HabitRepository::HabitRepository(const std::wstring& databasePath) {
    if (sqlite3_open16(databasePath.c_str(), &db_) != SQLITE_OK) {
        const std::string message = db_ ? sqlite3_errmsg(db_) : "SQLite open failed";
        if (db_) sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error(message);
    }
    try { initialize(); }
    catch (...) { sqlite3_close(db_); db_ = nullptr; throw; }
}

HabitRepository::~HabitRepository() {
    if (db_) sqlite3_close(db_);
}

void HabitRepository::initialize() {
    execute(db_, "PRAGMA foreign_keys=ON;");
    execute(db_, "PRAGMA journal_mode=WAL;");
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
    execute(db_, "PRAGMA user_version=1;");
}

void HabitRepository::add(const HabitRecord& habit) {
    if (habit.id.empty() || habit.name.empty() || habit.name.size() > 100 || !isValidSchedule(habit.schedule)) {
        throw std::invalid_argument("invalid habit");
    }
    Statement statement(db_, "INSERT INTO habits (id,name,description,frequency_type,weekdays_mask,interval_days,start_date,color,is_active,sort_order) VALUES (?,?,?,?,?,?,?,?,?,?);");
    auto* stmt = statement.get();
    bindText(stmt, 1, habit.id);
    bindText(stmt, 2, habit.name);
    bindText(stmt, 3, habit.description);
    sqlite3_bind_int(stmt, 4, frequencyValue(habit.schedule.frequency));
    sqlite3_bind_int(stmt, 5, habit.schedule.weekdaysMask);
    sqlite3_bind_int(stmt, 6, habit.schedule.intervalDays);
    bindText(stmt, 7, formatDate(habit.schedule.start));
    bindText(stmt, 8, habit.color);
    sqlite3_bind_int(stmt, 9, habit.active ? 1 : 0);
    sqlite3_bind_int(stmt, 10, habit.sortOrder);
    if (sqlite3_step(stmt) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
}

std::vector<HabitRecord> HabitRepository::listAll() const {
    Statement statement(db_, "SELECT id,name,description,frequency_type,weekdays_mask,interval_days,start_date,color,is_active,sort_order FROM habits ORDER BY sort_order,created_at_utc,id;");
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
    Statement statement(db_, "UPDATE habits SET is_active=? WHERE id=?;");
    sqlite3_bind_int(statement.get(), 1, active ? 1 : 0);
    bindText(statement.get(), 2, id);
    if (sqlite3_step(statement.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_));
}

} // namespace habit

