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
            const auto ninth = toDayNumber({2026, 12, 9});
            const auto eleventh = toDayNumber({2026, 12, 11});
            reopened.setCompleted(source.id, ninth, eleventh, 7, true);
            reopened.setCompleted(source.id, ninth, eleventh, 7, true);
            if (reopened.listCompletions(source.id).size() != 1) {
                throw std::runtime_error("completion was not idempotent");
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
                !reopened.listCompletions(source.id).empty()) {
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
        std::filesystem::remove(path);
        std::filesystem::remove(path.wstring() + L"-wal");
        std::filesystem::remove(path.wstring() + L"-shm");
        std::cout << "PASS: SQLite habits, completions, editing and undoable deletion\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}

