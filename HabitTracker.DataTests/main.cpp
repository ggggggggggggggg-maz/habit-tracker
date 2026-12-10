#include "../HabitTracker.Data/HabitRepository.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>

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
            if (repo.listAll().size() != 1) throw std::runtime_error("insert failed");
        }
        {
            HabitRepository reopened(path.wstring());
            const auto items = reopened.listAll();
            if (items.size() != 1 || items[0].name != source.name || items[0].description != source.description) {
                throw std::runtime_error("Unicode data did not survive reopen");
            }
            if (!isDue(items[0].schedule, toDayNumber({2026, 12, 9}))) {
                throw std::runtime_error("schedule did not survive reopen");
            }
            reopened.setActive(source.id, false);
            if (reopened.listAll()[0].active) throw std::runtime_error("active flag did not persist");
        }
        std::filesystem::remove(path);
        std::filesystem::remove(path.wstring() + L"-wal");
        std::filesystem::remove(path.wstring() + L"-shm");
        std::cout << "PASS: SQLite create, reopen, Unicode and active status\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}

