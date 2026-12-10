#pragma once

#include "../HabitTracker.Domain/Schedule.h"

#include <string>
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

class HabitRepository final {
public:
    explicit HabitRepository(const std::wstring& databasePath);
    ~HabitRepository();
    HabitRepository(const HabitRepository&) = delete;
    HabitRepository& operator=(const HabitRepository&) = delete;

    void add(const HabitRecord& habit);
    std::vector<HabitRecord> listAll() const;
    void setActive(const std::wstring& id, bool active);

private:
    sqlite3* db_ = nullptr;
    void initialize();
};

} // namespace habit

