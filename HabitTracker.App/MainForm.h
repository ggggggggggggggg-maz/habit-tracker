#pragma once

#include "HabitEditForm.h"
#include "../HabitTracker.Data/HabitRepository.h"
#include "../HabitTracker.Domain/Date.h"
#include "../HabitTracker.Domain/Schedule.h"
#include "../HabitTracker.Domain/Statistics.h"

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
    ListView^ statsList;
    Label^ todayCount;
    Button^ deleteButton;
    Button^ undoButton;
    System::Windows::Forms::Timer^ deleteTimer;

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
        BuildStatsPage(tabs);
        AddPlaceholderPage(tabs, L"Настройки", L"Здесь можно будет изменить часовой пояс и правила исправления отметок.");
        outer->Controls->Add(tabs, 0, 1);

        deleteTimer = gcnew System::Windows::Forms::Timer();
        deleteTimer->Interval = 500;
        deleteTimer->Tick += gcnew EventHandler(this, &MainForm::OnDeleteTimer);
        RefreshData();
    }

    ~MainForm() {
        if (deleteTimer != nullptr) {
            deleteTimer->Stop();
            delete deleteTimer;
        }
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
        todayCount->AutoSize = true;
        todayCount->Text = L"Загрузка...";
        todayCount->ForeColor = Color::FromArgb(90, 100, 115);
        todayCount->Margin = System::Windows::Forms::Padding(0, 9, 20, 0);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        actions->Controls->Add(todayCount);
        auto mark = gcnew Button();
        mark->Text = L"Отметить";
        mark->Width = 115;
        mark->Height = 32;
        mark->Click += gcnew EventHandler(this, &MainForm::OnMark);
        actions->Controls->Add(mark);
        auto unmark = gcnew Button();
        unmark->Text = L"Снять отметку";
        unmark->Width = 140;
        unmark->Height = 32;
        unmark->Click += gcnew EventHandler(this, &MainForm::OnUnmark);
        actions->Controls->Add(unmark);
        layout->Controls->Add(actions, 0, 1);
        todayList = MakeList();
        todayList->Columns->Add(L"Привычка", 260);
        todayList->Columns->Add(L"Выполнение", 135);
        todayList->Columns->Add(L"Расписание", 220);
        todayList->Columns->Add(L"Дата начала", 140);
        layout->Controls->Add(todayList, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildAllPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Все привычки");
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->RowStyles[1]->Height = 90;
        layout->Controls->Add(PageTitle(L"Все привычки"), 0, 0);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        auto add = gcnew Button();
        add->Text = L"+ Добавить привычку";
        add->Width = 180;
        add->Height = 32;
        add->Click += gcnew EventHandler(this, &MainForm::OnAdd);
        actions->Controls->Add(add);
        auto edit = gcnew Button();
        edit->Text = L"Изменить";
        edit->Width = 110;
        edit->Height = 32;
        edit->Click += gcnew EventHandler(this, &MainForm::OnEdit);
        actions->Controls->Add(edit);
        auto toggle = gcnew Button();
        toggle->Text = L"Включить / отключить";
        toggle->Width = 170;
        toggle->Height = 32;
        toggle->Click += gcnew EventHandler(this, &MainForm::OnToggle);
        actions->Controls->Add(toggle);
        deleteButton = gcnew Button();
        deleteButton->Text = L"Удалить";
        deleteButton->Width = 95;
        deleteButton->Height = 32;
        deleteButton->Click += gcnew EventHandler(this, &MainForm::OnDelete);
        actions->Controls->Add(deleteButton);
        undoButton = gcnew Button();
        undoButton->Text = L"Отменить удаление";
        undoButton->Width = 150;
        undoButton->Height = 32;
        undoButton->Enabled = false;
        undoButton->Click += gcnew EventHandler(this, &MainForm::OnUndoDelete);
        actions->Controls->Add(undoButton);
        auto moveUp = gcnew Button();
        moveUp->Text = L"Выше";
        moveUp->Width = 75;
        moveUp->Height = 32;
        moveUp->Click += gcnew EventHandler(this, &MainForm::OnMoveUp);
        actions->Controls->Add(moveUp);
        auto moveDown = gcnew Button();
        moveDown->Text = L"Ниже";
        moveDown->Width = 75;
        moveDown->Height = 32;
        moveDown->Click += gcnew EventHandler(this, &MainForm::OnMoveDown);
        actions->Controls->Add(moveDown);
        layout->Controls->Add(actions, 0, 1);
        allList = MakeList();
        allList->Columns->Add(L"Название", 250);
        allList->Columns->Add(L"Расписание", 220);
        allList->Columns->Add(L"Состояние", 130);
        allList->Columns->Add(L"Дата начала", 120);
        layout->Controls->Add(allList, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildStatsPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Статистика");
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Серии и результаты"), 0, 0);
        auto note = gcnew Label();
        note->Text = L"Неделя: последние 7 дней. Месяц: с первого числа по сегодня.";
        note->Dock = DockStyle::Fill;
        note->ForeColor = Color::FromArgb(90, 100, 115);
        layout->Controls->Add(note, 0, 1);
        statsList = MakeList();
        statsList->Columns->Add(L"Привычка", 180);
        statsList->Columns->Add(L"Текущая серия", 120);
        statsList->Columns->Add(L"Лучшая серия", 120);
        statsList->Columns->Add(L"Неделя", 250);
        statsList->Columns->Add(L"Месяц", 250);
        layout->Controls->Add(statsList, 0, 2);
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

    static String^ SummaryText(const habit::PeriodStats& stats) {
        if (stats.due == 0) return L"Нет запланированных дней";
        const int percent = static_cast<int>(100.0 * stats.completed / stats.due + 0.5);
        return String::Format(L"{0}/{1} ({2}%), пропусков: {3}",
            stats.completed, stats.due, percent, stats.missed);
    }

    static std::wstring UtcText(DateTime value) {
        return Native(value.ToUniversalTime().ToString(L"yyyy-MM-ddTHH:mm:ss.fffZ",
            System::Globalization::CultureInfo::InvariantCulture));
    }

    void RefreshData() {
        try {
            repository_->purgeExpiredDeletes(UtcText(DateTime::UtcNow));
            const auto pending = repository_->listPendingDeletes();
            deleteButton->Enabled = pending.empty();
            undoButton->Enabled = !pending.empty();
            deleteTimer->Enabled = !pending.empty();
            if (pending.empty()) {
                undoButton->Text = L"Отменить удаление";
                undoButton->Tag = nullptr;
            } else {
                undoButton->Tag = Managed(pending.front().id);
                const auto deadline = DateTime::Parse(Managed(pending.front().untilUtc),
                    System::Globalization::CultureInfo::InvariantCulture,
                    System::Globalization::DateTimeStyles::RoundtripKind);
                const int seconds = Math::Max(0, static_cast<int>(
                    Math::Ceiling((deadline - DateTime::UtcNow).TotalSeconds)));
                undoButton->Text = String::Format(L"Отменить ({0} с)", seconds);
            }
            todayList->Items->Clear();
            allList->Items->Clear();
            statsList->Items->Clear();
            auto today = DateTime::Today;
            const auto day = habit::toDayNumber({today.Year, static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            const auto items = repository_->listAll();
            int dueCount = 0;
            int doneCount = 0;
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
                const auto completions = repository_->listCompletions(record.id);
                const auto week = habit::summarize(record.schedule, completions, day - 6, day, day);
                const auto monthStart = habit::toDayNumber({today.Year,
                    static_cast<unsigned>(today.Month), 1});
                const auto month = habit::summarize(record.schedule, completions, monthStart, day, day);
                auto statsRow = gcnew ListViewItem(name);
                statsRow->SubItems->Add(Convert::ToString(habit::currentStreak(record.schedule, completions, day)));
                statsRow->SubItems->Add(Convert::ToString(habit::bestStreak(record.schedule, completions, day)));
                statsRow->SubItems->Add(SummaryText(week));
                statsRow->SubItems->Add(SummaryText(month));
                statsList->Items->Add(statsRow);
                if (record.active && habit::isDue(record.schedule, day)) {
                    ++dueCount;
                    const bool completed = completions.count(day) != 0;
                    if (completed) ++doneCount;
                    auto todayRow = gcnew ListViewItem(name);
                    todayRow->Tag = Managed(record.id);
                    todayRow->SubItems->Add(completed ? L"Выполнено" : L"Ожидается");
                    todayRow->SubItems->Add(schedule);
                    todayRow->SubItems->Add(startText);
                    todayList->Items->Add(todayRow);
                }
            }
            todayCount->Text = String::Format(L"Сегодня: {0} из {1}", doneCount, dueCount);
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось загрузить привычки из базы данных.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnAdd(Object^, EventArgs^) {
        auto dialog = gcnew HabitEditForm();
        if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
            habit::HabitRecord record;
            record.id = Native(Guid::NewGuid().ToString(L"D"));
            ApplyDialog(record, dialog);
            try {
                repository_->add(record);
                RefreshData();
            } catch (const std::exception&) {
                MessageBox::Show(this, L"Не удалось сохранить привычку. Проверьте данные и доступность базы.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
            }
        }
        delete dialog;
    }

    static void ApplyDialog(habit::HabitRecord& record, HabitEditForm^ dialog) {
        record.name = Native(dialog->HabitName);
        record.description = Native(dialog->Description);
        record.color = Native(dialog->ColorHex);
        auto date = dialog->StartDate;
        record.schedule.start = habit::toDayNumber({date.Year, static_cast<unsigned>(date.Month), static_cast<unsigned>(date.Day)});
        record.schedule.frequency = static_cast<habit::Frequency>(dialog->FrequencyIndex);
        record.schedule.weekdaysMask = static_cast<std::uint8_t>(dialog->WeekdayMask);
        record.schedule.intervalDays = dialog->IntervalDays;
    }

    void OnEdit(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(allList->SelectedItems[0]->Tag));
            for (auto record : repository_->listAll()) {
                if (record.id != id) continue;
                auto dialog = gcnew HabitEditForm();
                dialog->LoadHabit(record);
                if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
                    ApplyDialog(record, dialog);
                    repository_->update(record);
                    RefreshData();
                }
                delete dialog;
                return;
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить привычку.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnMark(Object^, EventArgs^) { SetSelectedCompleted(true); }
    void OnUnmark(Object^, EventArgs^) { SetSelectedCompleted(false); }

    void SetSelectedCompleted(bool completed) {
        if (todayList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(todayList->SelectedItems[0]->Tag));
            auto today = DateTime::Today;
            const auto day = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            repository_->setCompleted(id, day, day, 0, completed);
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось сохранить отметку. Проверьте доступность базы.",
                L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnDelete(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        const auto selected = allList->SelectedItems[0];
        const auto answer = MessageBox::Show(this,
            String::Format(L"Удалить привычку «{0}»? У вас будет 5 секунд на отмену.", selected->Text),
            L"Подтверждение удаления", MessageBoxButtons::YesNo, MessageBoxIcon::Warning);
        if (answer != System::Windows::Forms::DialogResult::Yes) return;
        try {
            repository_->markPendingDelete(Native(safe_cast<String^>(selected->Tag)),
                UtcText(DateTime::UtcNow.AddSeconds(5)));
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось удалить привычку.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnUndoDelete(Object^, EventArgs^) {
        if (undoButton->Tag == nullptr) return;
        try {
            const bool restored = repository_->undoPendingDelete(
                Native(safe_cast<String^>(undoButton->Tag)), UtcText(DateTime::UtcNow));
            RefreshData();
            if (!restored) MessageBox::Show(this, L"Время отмены уже истекло.",
                L"Удаление завершено", MessageBoxButtons::OK, MessageBoxIcon::Information);
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось отменить удаление.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnDeleteTimer(Object^, EventArgs^) { RefreshData(); }

    void OnMoveUp(Object^, EventArgs^) { MoveSelected(-1); }
    void OnMoveDown(Object^, EventArgs^) { MoveSelected(1); }

    void MoveSelected(int direction) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(allList->SelectedItems[0]->Tag));
            if (!repository_->move(id, direction)) return;
            RefreshData();
            for each (ListViewItem ^ row in allList->Items) {
                if (Native(safe_cast<String^>(row->Tag)) == id) {
                    row->Selected = true;
                    row->EnsureVisible();
                    break;
                }
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить порядок привычек.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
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

