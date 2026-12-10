#pragma once

#include "HabitEditForm.h"
#include "../HabitTracker.Data/HabitRepository.h"
#include "../HabitTracker.Domain/Date.h"
#include "../HabitTracker.Domain/Schedule.h"

#include <vcclr.h>
#include <string>
#include <vector>

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

public ref class MainForm sealed : Form {
private:
    habit::HabitRepository* repository_;
    ListView^ todayList;
    ListView^ allList;
    Label^ todayCount;

public:
    explicit MainForm(habit::HabitRepository* repository) : repository_(repository) {
        Text = L"Трекер привычек";
        StartPosition = FormStartPosition::CenterScreen;
        MinimumSize = Drawing::Size(800, 600);
        Size = Drawing::Size(1000, 700);
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::Dpi;
        BackColor = Color::FromArgb(247, 248, 250);

        auto outer = gcnew TableLayoutPanel();
        outer->Dock = DockStyle::Fill;
        outer->RowCount = 2;
        outer->ColumnCount = 1;
        outer->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 88));
        outer->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        Controls->Add(outer);

        auto heading = gcnew Panel();
        heading->Dock = DockStyle::Fill;
        heading->BackColor = Color::White;
        auto title = gcnew Label();
        title->Text = L"Трекер привычек";
        title->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
        title->ForeColor = Color::FromArgb(31, 41, 55);
        title->AutoSize = true;
        title->Location = Point(24, 16);
        heading->Controls->Add(title);
        auto subtitle = gcnew Label();
        subtitle->Text = L"Планируйте и отмечайте важное каждый день";
        subtitle->Font = gcnew Drawing::Font(L"Segoe UI", 10);
        subtitle->ForeColor = Color::FromArgb(90, 100, 115);
        subtitle->AutoSize = true;
        subtitle->Location = Point(26, 53);
        heading->Controls->Add(subtitle);
        outer->Controls->Add(heading, 0, 0);

        auto tabs = gcnew TabControl();
        tabs->Dock = DockStyle::Fill;
        tabs->Font = gcnew Drawing::Font(L"Segoe UI", 10);
        tabs->Padding = Drawing::Point(16, 8);
        BuildTodayPage(tabs);
        BuildAllPage(tabs);
        AddPlaceholderPage(tabs, L"Статистика", L"Серии, сводка и график появятся после подключения отметок.");
        AddPlaceholderPage(tabs, L"Настройки", L"Здесь можно будет изменить часовой пояс и правила исправления отметок.");
        outer->Controls->Add(tabs, 0, 1);

        RefreshData();
    }

private:
    static std::wstring Native(String^ text) {
        pin_ptr<const wchar_t> chars = PtrToStringChars(text);
        return std::wstring(chars);
    }

    static String^ Managed(const std::wstring& text) {
        return gcnew String(text.c_str());
    }

    static ListView^ MakeList() {
        auto list = gcnew ListView();
        list->Dock = DockStyle::Fill;
        list->View = System::Windows::Forms::View::Details;
        list->FullRowSelect = true;
        list->HideSelection = false;
        list->GridLines = true;
        return list;
    }

    static TableLayoutPanel^ PageLayout(TabPage^ page) {
        auto panel = gcnew TableLayoutPanel();
        panel->Dock = DockStyle::Fill;
        panel->Padding = System::Windows::Forms::Padding(22);
        panel->ColumnCount = 1;
        panel->RowCount = 3;
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 48));
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 54));
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        page->Controls->Add(panel);
        return panel;
    }

    static Label^ PageTitle(String^ text) {
        auto label = gcnew Label();
        label->Text = text;
        label->Dock = DockStyle::Fill;
        label->Font = gcnew Drawing::Font(L"Segoe UI", 16, FontStyle::Bold);
        label->ForeColor = Color::FromArgb(31, 41, 55);
        return label;
    }

    void BuildTodayPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Сегодня");
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Запланировано сегодня"), 0, 0);
        todayCount = gcnew Label();
        todayCount->Dock = DockStyle::Fill;
        todayCount->Text = L"Загрузка...";
        todayCount->ForeColor = Color::FromArgb(90, 100, 115);
        layout->Controls->Add(todayCount, 0, 1);
        todayList = MakeList();
        todayList->Columns->Add(L"Привычка", 300);
        todayList->Columns->Add(L"Расписание", 220);
        todayList->Columns->Add(L"Дата начала", 140);
        layout->Controls->Add(todayList, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildAllPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Все привычки");
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Все привычки"), 0, 0);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        auto add = gcnew Button();
        add->Text = L"+ Добавить привычку";
        add->Width = 180;
        add->Height = 32;
        add->Click += gcnew EventHandler(this, &MainForm::OnAdd);
        actions->Controls->Add(add);
        auto toggle = gcnew Button();
        toggle->Text = L"Включить / отключить";
        toggle->Width = 170;
        toggle->Height = 32;
        toggle->Click += gcnew EventHandler(this, &MainForm::OnToggle);
        actions->Controls->Add(toggle);
        layout->Controls->Add(actions, 0, 1);
        allList = MakeList();
        allList->Columns->Add(L"Название", 250);
        allList->Columns->Add(L"Расписание", 220);
        allList->Columns->Add(L"Состояние", 130);
        allList->Columns->Add(L"Дата начала", 120);
        layout->Controls->Add(allList, 0, 2);
        tabs->TabPages->Add(page);
    }

    static void AddPlaceholderPage(TabControl^ tabs, String^ name, String^ detail) {
        auto page = gcnew TabPage(name);
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(name), 0, 0);
        auto note = gcnew Label();
        note->Text = detail;
        note->Dock = DockStyle::Fill;
        note->ForeColor = Color::FromArgb(90, 100, 115);
        layout->Controls->Add(note, 0, 1);
        tabs->TabPages->Add(page);
    }

    static String^ ScheduleText(const habit::Schedule& schedule) {
        if (schedule.frequency == habit::Frequency::Daily) return L"Каждый день";
        if (schedule.frequency == habit::Frequency::Interval) return String::Format(L"Каждые {0} дн.", schedule.intervalDays);
        array<String^>^ names = {L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб", L"Вс"};
        auto selected = gcnew System::Collections::Generic::List<String^>();
        for (int i = 0; i < 7; ++i) if ((schedule.weekdaysMask & (1 << i)) != 0) selected->Add(names[i]);
        return String::Join(L", ", selected->ToArray());
    }

    void RefreshData() {
        try {
            todayList->Items->Clear();
            allList->Items->Clear();
            auto today = DateTime::Today;
            const auto day = habit::toDayNumber({today.Year, static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            const auto items = repository_->listAll();
            int dueCount = 0;
            for (const auto& record : items) {
                auto name = Managed(record.name);
                auto schedule = ScheduleText(record.schedule);
                auto start = habit::fromDayNumber(record.schedule.start);
                auto startText = String::Format(L"{0:D2}.{1:D2}.{2:D4}", start.day, start.month, start.year);
                auto allRow = gcnew ListViewItem(name);
                allRow->Tag = Managed(record.id);
                allRow->SubItems->Add(schedule);
                allRow->SubItems->Add(record.active ? L"Активна" : L"Отключена");
                allRow->SubItems->Add(startText);
                allList->Items->Add(allRow);
                if (record.active && habit::isDue(record.schedule, day)) {
                    ++dueCount;
                    auto todayRow = gcnew ListViewItem(name);
                    todayRow->SubItems->Add(schedule);
                    todayRow->SubItems->Add(startText);
                    todayList->Items->Add(todayRow);
                }
            }
            todayCount->Text = String::Format(L"Всего на сегодня: {0}. Отметки выполнения будут добавлены на следующем этапе.", dueCount);
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось загрузить привычки из базы данных.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnAdd(Object^, EventArgs^) {
        auto dialog = gcnew HabitEditForm();
        if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
            habit::HabitRecord record;
            record.id = Native(Guid::NewGuid().ToString(L"D"));
            record.name = Native(dialog->HabitName);
            record.description = Native(dialog->Description);
            record.color = Native(dialog->ColorHex);
            auto date = dialog->StartDate;
            record.schedule.start = habit::toDayNumber({date.Year, static_cast<unsigned>(date.Month), static_cast<unsigned>(date.Day)});
            record.schedule.frequency = static_cast<habit::Frequency>(dialog->FrequencyIndex);
            record.schedule.weekdaysMask = static_cast<std::uint8_t>(dialog->WeekdayMask);
            record.schedule.intervalDays = dialog->IntervalDays;
            try {
                repository_->add(record);
                RefreshData();
            } catch (const std::exception&) {
                MessageBox::Show(this, L"Не удалось сохранить привычку. Проверьте данные и доступность базы.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
            }
        }
        delete dialog;
    }

    void OnToggle(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка", MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        auto selected = allList->SelectedItems[0];
        const bool active = selected->SubItems[2]->Text == L"Активна";
        try {
            repository_->setActive(Native(safe_cast<String^>(selected->Tag)), !active);
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить состояние привычки.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }
};

} // namespace HabitTrackerApp

