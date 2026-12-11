#pragma once

#include "../HabitTracker.Data/HabitRepository.h"
#include "../HabitTracker.Domain/Date.h"
#include "../HabitTracker.Domain/Schedule.h"
#include "../HabitTracker.Domain/Statistics.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

public ref class HabitDetailsForm sealed : Form {
public:
    HabitDetailsForm(const habit::HabitRecord& habit,
        const std::optional<habit::ReminderRecord>& reminder,
        const std::set<habit::DayNumber>& completions,
        habit::DayNumber today) {
        Text = L"Карточка привычки";
        StartPosition = FormStartPosition::CenterParent;
        MinimumSize = Drawing::Size(540, 520);
        Size = Drawing::Size(650, 650);
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::Dpi;
        BackColor = Color::FromArgb(243, 244, 250);
        Font = gcnew Drawing::Font(L"Segoe UI", 10);
        auto body = gcnew TableLayoutPanel();
        body->Dock = DockStyle::Fill;
        body->Padding = System::Windows::Forms::Padding(20);
        body->ColumnCount = 1;
        body->RowCount = 4;
        body->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        body->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 50));
        Controls->Add(body);
        auto title = gcnew Label();
        title->Text = gcnew String(habit.name.c_str());
        title->Dock = DockStyle::Fill;
        title->AutoSize = true;
        title->Font = gcnew Drawing::Font(L"Segoe UI", 17, FontStyle::Bold);
        title->ForeColor = Color::FromArgb(45, 37, 100);
        title->Margin = System::Windows::Forms::Padding(0, 0, 0, 12);
        body->Controls->Add(title, 0, 0);
        auto start = habit::fromDayNumber(habit.schedule.start);
        String^ schedule = habit.schedule.frequency == habit::Frequency::Daily ? L"Каждый день" :
            habit.schedule.frequency == habit::Frequency::Interval ?
            String::Format(L"Каждые {0} дн.", habit.schedule.intervalDays) : L"По выбранным дням недели";
        if (habit.schedule.frequency == habit::Frequency::SelectedWeekdays) {
            array<String^>^ names = {L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб", L"Вс"};
            auto chosen = gcnew System::Collections::Generic::List<String^>();
            for (int i = 0; i < 7; ++i)
                if ((habit.schedule.weekdaysMask & (1 << i)) != 0) chosen->Add(names[i]);
            schedule += L": " + String::Join(L", ", chosen->ToArray());
        }
        String^ reminderText = !reminder || !reminder->enabled ? L"Выключено" :
            String::Format(L"{0:D2}:{1:D2}, отложить на {2} мин.",
                reminder->hour, reminder->minute, reminder->snoozeMinutes);
        auto info = gcnew Label();
        info->Text = String::Format(
            L"Описание: {0}\r\nРасписание: {1}\r\nДата начала: {2:D2}.{3:D2}.{4:D4}\r\n"
            L"Состояние: {5}    Цвет: {9}\r\nНапоминание: {6}\r\nТекущая серия: {7} дн.    Лучшая серия: {8} дн.",
            gcnew String(habit.description.c_str()), schedule, start.day, start.month, start.year,
            habit.active ? L"Активна" : L"Отключена", reminderText,
            habit::currentStreak(habit.schedule, completions, today),
            habit::bestStreak(habit.schedule, completions, today),
            gcnew String(habit.color.c_str()));
        info->Dock = DockStyle::Fill;
        info->AutoSize = true;
        info->Margin = System::Windows::Forms::Padding(0, 0, 0, 14);
        body->Controls->Add(info, 0, 1);
        auto history = gcnew ListView();
        history->Dock = DockStyle::Fill;
        history->View = View::Details;
        history->FullRowSelect = true;
        history->BorderStyle = BorderStyle::None;
        history->Columns->Add(L"Дата", 125);
        history->Columns->Add(L"Состояние", 260);
        for (auto day = today; day >= today - 29 && day >= habit.schedule.start; --day) {
            const auto date = habit::fromDayNumber(day);
            const bool due = habit::isDue(habit.schedule, day);
            const bool done = completions.count(day) != 0;
            auto row = gcnew ListViewItem(String::Format(L"{0:D2}.{1:D2}.{2:D4}",
                date.day, date.month, date.year));
            row->SubItems->Add(done ? (due ? L"Выполнено" : L"Вне расписания") :
                (due ? (day == today ? L"Ожидается сегодня" : L"Пропущено") : L"Не планировалось"));
            row->BackColor = history->Items->Count % 2 == 0 ? Color::White : Color::FromArgb(249, 249, 253);
            history->Items->Add(row);
        }
        body->Controls->Add(history, 0, 2);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        actions->FlowDirection = FlowDirection::RightToLeft;
        auto close = gcnew Button();
        close->Text = L"Закрыть";
        close->Width = 100;
        close->DialogResult = System::Windows::Forms::DialogResult::Cancel;
        actions->Controls->Add(close);
        auto remove = gcnew Button();
        remove->Text = L"Удалить";
        remove->Width = 100;
        remove->DialogResult = System::Windows::Forms::DialogResult::No;
        actions->Controls->Add(remove);
        auto edit = gcnew Button();
        edit->Text = L"Изменить";
        edit->Width = 100;
        edit->DialogResult = System::Windows::Forms::DialogResult::Yes;
        edit->BackColor = Color::FromArgb(79, 70, 229);
        edit->ForeColor = Color::White;
        edit->FlatStyle = FlatStyle::Flat;
        edit->FlatAppearance->BorderSize = 0;
        actions->Controls->Add(edit);
        body->Controls->Add(actions, 0, 3);
        CancelButton = close;
    }
};

} // namespace HabitTrackerApp
