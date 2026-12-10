#pragma once

#include "HabitEditForm.h"
#include "HistoryChart.h"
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
    ListView^ historyList;
    HistoryChart^ historyChart;
    Panel^ historyHost;
    ComboBox^ statsPeriodBox;
    bool refreshingStats = false;
    Label^ todayCount;
    Label^ dayTitle;
    DateTimePicker^ dayPicker;
    ComboBox^ timezoneBox;
    ComboBox^ pastDaysBox;
    System::Collections::Generic::List<TimeZoneInfo^>^ zoneChoices;
    bool updatingDayPicker = false;
    Button^ deleteButton;
    Button^ undoButton;
    System::Windows::Forms::Timer^ deleteTimer;

public:
    explicit MainForm(habit::HabitRepository* repository) : repository_(repository) {
        auto settings = repository_->getSettings();
        if (settings.timeZoneId.empty()) {
            settings.timeZoneId = Native(TimeZoneInfo::Local->Id);
            repository_->saveSettings(settings);
        }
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
        BuildSettingsPage(tabs);
        outer->Controls->Add(tabs, 0, 1);

        deleteTimer = gcnew System::Windows::Forms::Timer();
        deleteTimer->Interval = 500;
        deleteTimer->Tick += gcnew EventHandler(this, &MainForm::OnDeleteTimer);
        RefreshData();
    }

    void RefreshVisibleData() {
        SyncDayPicker();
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
        dayTitle = PageTitle(L"Запланировано сегодня");
        layout->Controls->Add(dayTitle, 0, 0);
        todayCount = gcnew Label();
        todayCount->AutoSize = true;
        todayCount->Text = L"Загрузка...";
        todayCount->ForeColor = Color::FromArgb(90, 100, 115);
        todayCount->Margin = System::Windows::Forms::Padding(0, 9, 20, 0);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        actions->Controls->Add(todayCount);
        auto dateLabel = gcnew Label();
        dateLabel->Text = L"Дата:";
        dateLabel->AutoSize = true;
        dateLabel->Margin = System::Windows::Forms::Padding(0, 9, 3, 0);
        actions->Controls->Add(dateLabel);
        dayPicker = gcnew DateTimePicker();
        dayPicker->Format = DateTimePickerFormat::Short;
        dayPicker->Width = 125;
        auto localToday = CurrentLocalDate();
        dayPicker->Value = localToday;
        dayPicker->MinDate = localToday.AddDays(-repository_->getSettings().pastEditDays);
        dayPicker->MaxDate = localToday;
        dayPicker->Enabled = repository_->getSettings().pastEditDays > 0;
        dayPicker->ValueChanged += gcnew EventHandler(this, &MainForm::OnDateChanged);
        actions->Controls->Add(dayPicker);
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
        auto controls = gcnew FlowLayoutPanel();
        controls->Dock = DockStyle::Fill;
        auto note = gcnew Label();
        note->Text = L"Неделя: последние 7 дней. Месяц: с первого числа по сегодня.";
        note->AutoSize = true;
        note->Margin = System::Windows::Forms::Padding(0, 9, 18, 0);
        note->ForeColor = Color::FromArgb(90, 100, 115);
        controls->Controls->Add(note);
        statsPeriodBox = gcnew ComboBox();
        statsPeriodBox->DropDownStyle = ComboBoxStyle::DropDownList;
        statsPeriodBox->Items->AddRange(gcnew array<Object^>{L"График: неделя", L"График: месяц"});
        statsPeriodBox->SelectedIndex = 0;
        statsPeriodBox->Width = 160;
        statsPeriodBox->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnStatsPeriodChanged);
        controls->Controls->Add(statsPeriodBox);
        layout->Controls->Add(controls, 0, 1);
        auto body = gcnew TableLayoutPanel();
        body->Dock = DockStyle::Fill;
        body->ColumnCount = 1;
        body->RowCount = 4;
        body->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 128));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 32));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 102));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        statsList = MakeList();
        statsList->Columns->Add(L"Привычка", 180);
        statsList->Columns->Add(L"Текущая серия", 120);
        statsList->Columns->Add(L"Лучшая серия", 120);
        statsList->Columns->Add(L"Неделя", 250);
        statsList->Columns->Add(L"Месяц", 250);
        statsList->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnStatsSelectionChanged);
        body->Controls->Add(statsList, 0, 0);
        auto legend = gcnew Label();
        legend->Text = L"✓ выполнено   × пропущено   ? ожидается сегодня   – не планировалось   ! вне расписания";
        legend->Dock = DockStyle::Fill;
        legend->ForeColor = Color::FromArgb(65, 75, 90);
        body->Controls->Add(legend, 0, 1);
        historyHost = gcnew Panel();
        historyHost->Dock = DockStyle::Fill;
        historyHost->AutoScroll = true;
        historyHost->BackColor = Color::White;
        historyChart = gcnew HistoryChart();
        historyHost->Controls->Add(historyChart);
        body->Controls->Add(historyHost, 0, 2);
        historyList = MakeList();
        historyList->Columns->Add(L"Дата", 120);
        historyList->Columns->Add(L"День", 100);
        historyList->Columns->Add(L"Состояние", 300);
        body->Controls->Add(historyList, 0, 3);
        layout->Controls->Add(body, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildSettingsPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Настройки");
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Настройки"), 0, 0);
        auto note = gcnew Label();
        note->Text = L"Часовой пояс определяет текущую дату; сохранённые отметки остаются на своих датах.";
        note->Dock = DockStyle::Fill;
        note->ForeColor = Color::FromArgb(90, 100, 115);
        layout->Controls->Add(note, 0, 1);
        auto fields = gcnew TableLayoutPanel();
        fields->Dock = DockStyle::Fill;
        fields->ColumnCount = 2;
        fields->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Absolute, 190));
        fields->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100));
        fields->RowCount = 4;
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 54));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 54));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 64));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        auto zoneLabel = gcnew Label();
        zoneLabel->Text = L"Часовой пояс Windows";
        zoneLabel->Dock = DockStyle::Fill;
        zoneLabel->TextAlign = ContentAlignment::MiddleLeft;
        fields->Controls->Add(zoneLabel, 0, 0);
        timezoneBox = gcnew ComboBox();
        timezoneBox->DropDownStyle = ComboBoxStyle::DropDownList;
        timezoneBox->Dock = DockStyle::Fill;
        timezoneBox->DropDownWidth = 640;
        zoneChoices = gcnew System::Collections::Generic::List<TimeZoneInfo^>();
        const auto settings = repository_->getSettings();
        for each (TimeZoneInfo ^ zone in TimeZoneInfo::GetSystemTimeZones()) {
            const int index = timezoneBox->Items->Add(zone->DisplayName + L" (" + zone->Id + L")");
            zoneChoices->Add(zone);
            if (Native(zone->Id) == settings.timeZoneId) timezoneBox->SelectedIndex = index;
        }
        fields->Controls->Add(timezoneBox, 1, 0);
        auto pastLabel = gcnew Label();
        pastLabel->Text = L"Исправление прошлых дней";
        pastLabel->Dock = DockStyle::Fill;
        pastLabel->TextAlign = ContentAlignment::MiddleLeft;
        fields->Controls->Add(pastLabel, 0, 1);
        pastDaysBox = gcnew ComboBox();
        pastDaysBox->DropDownStyle = ComboBoxStyle::DropDownList;
        pastDaysBox->Items->AddRange(gcnew array<Object^>{L"Только сегодня", L"7 дней", L"30 дней"});
        pastDaysBox->SelectedIndex = settings.pastEditDays == 7 ? 1 :
            (settings.pastEditDays == 30 ? 2 : 0);
        pastDaysBox->Width = 180;
        fields->Controls->Add(pastDaysBox, 1, 1);
        auto save = gcnew Button();
        save->Text = L"Сохранить настройки";
        save->Width = 190;
        save->Height = 34;
        save->Click += gcnew EventHandler(this, &MainForm::OnSaveSettings);
        fields->Controls->Add(save, 1, 2);
        auto privacy = gcnew Label();
        privacy->Text = L"Данные хранятся на этом компьютере в %LOCALAPPDATA%\\HabitTracker\\habits.db. "
                        L"База не зашифрована; доступ к ней ограничивается правами пользователя Windows. "
                        L"После закрытия окна приложение остаётся в трее.";
        privacy->Dock = DockStyle::Fill;
        privacy->AutoSize = false;
        fields->Controls->Add(privacy, 0, 3);
        fields->SetColumnSpan(privacy, 2);
        layout->Controls->Add(fields, 0, 2);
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

    DateTime CurrentLocalDate() {
        const auto settings = repository_->getSettings();
        TimeZoneInfo^ zone = TimeZoneInfo::Local;
        try {
            if (!settings.timeZoneId.empty()) {
                zone = TimeZoneInfo::FindSystemTimeZoneById(Managed(settings.timeZoneId));
            }
        } catch (TimeZoneNotFoundException^) {
            zone = TimeZoneInfo::Local;
        } catch (InvalidTimeZoneException^) {
            zone = TimeZoneInfo::Local;
        }
        return TimeZoneInfo::ConvertTimeFromUtc(DateTime::UtcNow, zone).Date;
    }

    void OnStatsPeriodChanged(Object^, EventArgs^) { UpdateHistory(); }
    void OnStatsSelectionChanged(Object^, EventArgs^) {
        if (!refreshingStats) UpdateHistory();
    }

    void UpdateHistory() {
        if (historyList == nullptr || historyChart == nullptr) return;
        historyList->Items->Clear();
        if (statsList->SelectedItems->Count == 0) {
            historyChart->SetData(gcnew array<int>(0), gcnew array<int>(0));
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(statsList->SelectedItems[0]->Tag));
            auto today = CurrentLocalDate();
            const auto todayDay = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            const auto monthStart = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), 1});
            const auto first = statsPeriodBox->SelectedIndex == 1 ? monthStart : todayDay - 6;
            array<String^>^ weekdayNames = {L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб", L"Вс"};
            for (const auto& record : repository_->listAll()) {
                if (record.id != id) continue;
                const auto completions = repository_->listCompletions(id);
                const int count = todayDay - first + 1;
                auto days = gcnew array<int>(count);
                auto states = gcnew array<int>(count);
                for (int i = 0; i < count; ++i) {
                    const auto date = first + i;
                    const bool due = habit::isDue(record.schedule, date);
                    const bool done = completions.count(date) != 0;
                    const int stateCode = !due ? (done ? 4 : 0) :
                        (done ? 1 : (date == todayDay ? 3 : 2));
                    const auto civil = habit::fromDayNumber(date);
                    days[i] = static_cast<int>(civil.day);
                    states[i] = stateCode;
                    auto row = gcnew ListViewItem(String::Format(L"{0:D2}.{1:D2}.{2:D4}",
                        civil.day, civil.month, civil.year));
                    row->SubItems->Add(weekdayNames[habit::isoWeekday(date) - 1]);
                    row->SubItems->Add(stateCode == 0 ? L"Не планировалось" :
                        stateCode == 1 ? L"Выполнено" :
                        stateCode == 2 ? L"Пропущено" :
                        stateCode == 3 ? L"Ожидается сегодня" : L"Вне текущего расписания");
                    historyList->Items->Insert(0, row);
                }
                historyChart->SetData(days, states);
                return;
            }
        } catch (const std::exception&) {
            historyList->Items->Clear();
            historyChart->SetData(gcnew array<int>(0), gcnew array<int>(0));
        }
    }

    void SyncDayPicker() {
        updatingDayPicker = true;
        auto today = CurrentLocalDate();
        dayPicker->MinDate = DateTime(1753, 1, 1);
        dayPicker->MaxDate = DateTime(9998, 12, 31);
        dayPicker->Value = today;
        dayPicker->MinDate = today.AddDays(-repository_->getSettings().pastEditDays);
        dayPicker->MaxDate = today;
        dayPicker->Enabled = repository_->getSettings().pastEditDays > 0;
        updatingDayPicker = false;
    }

    void OnDateChanged(Object^, EventArgs^) {
        if (!updatingDayPicker && statsList != nullptr) RefreshData();
    }

    void OnSaveSettings(Object^, EventArgs^) {
        if (timezoneBox->SelectedIndex < 0) return;
        try {
            auto settings = repository_->getSettings();
            settings.timeZoneId = Native(zoneChoices[timezoneBox->SelectedIndex]->Id);
            settings.pastEditDays = pastDaysBox->SelectedIndex == 1 ? 7 :
                (pastDaysBox->SelectedIndex == 2 ? 30 : 0);
            repository_->saveSettings(settings);
            SyncDayPicker();
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось сохранить настройки.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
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
            String^ selectedStatsId = statsList->SelectedItems->Count > 0 ?
                safe_cast<String^>(statsList->SelectedItems[0]->Tag) : nullptr;
            refreshingStats = true;
            statsList->Items->Clear();
            auto today = CurrentLocalDate();
            auto selectedDate = dayPicker->Value.Date;
            const auto day = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            const auto selectedDay = habit::toDayNumber({selectedDate.Year,
                static_cast<unsigned>(selectedDate.Month), static_cast<unsigned>(selectedDate.Day)});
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
                statsRow->Tag = Managed(record.id);
                statsRow->SubItems->Add(Convert::ToString(habit::currentStreak(record.schedule, completions, day)));
                statsRow->SubItems->Add(Convert::ToString(habit::bestStreak(record.schedule, completions, day)));
                statsRow->SubItems->Add(SummaryText(week));
                statsRow->SubItems->Add(SummaryText(month));
                statsList->Items->Add(statsRow);
                if (record.active && habit::isDue(record.schedule, selectedDay)) {
                    ++dueCount;
                    const bool completed = completions.count(selectedDay) != 0;
                    if (completed) ++doneCount;
                    auto todayRow = gcnew ListViewItem(name);
                    todayRow->Tag = Managed(record.id);
                    todayRow->SubItems->Add(completed ? L"Выполнено" : L"Ожидается");
                    todayRow->SubItems->Add(schedule);
                    todayRow->SubItems->Add(startText);
                    todayList->Items->Add(todayRow);
                }
            }
            const bool showingToday = selectedDate == today;
            dayTitle->Text = showingToday ? L"Запланировано сегодня" :
                String::Format(L"Запланировано на {0:dd.MM.yyyy}", selectedDate);
            todayCount->Text = showingToday ?
                String::Format(L"Сегодня: {0} из {1}", doneCount, dueCount) :
                String::Format(L"{0:dd.MM.yyyy}: {1} из {2}", selectedDate, doneCount, dueCount);
            if (statsList->Items->Count > 0) {
                ListViewItem^ selected = statsList->Items[0];
                for each (ListViewItem ^ row in statsList->Items) {
                    if (selectedStatsId != nullptr &&
                        safe_cast<String^>(row->Tag) == selectedStatsId) {
                        selected = row;
                        break;
                    }
                }
                selected->Selected = true;
            }
            refreshingStats = false;
            UpdateHistory();
        } catch (const std::exception&) {
            refreshingStats = false;
            MessageBox::Show(this, L"Не удалось загрузить привычки из базы данных.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnAdd(Object^, EventArgs^) {
        auto dialog = gcnew HabitEditForm();
        dialog->SetDefaultStartDate(CurrentLocalDate());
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
            auto today = CurrentLocalDate();
            auto selectedDate = dayPicker->Value.Date;
            const auto selectedDay = habit::toDayNumber({selectedDate.Year,
                static_cast<unsigned>(selectedDate.Month), static_cast<unsigned>(selectedDate.Day)});
            const auto todayDay = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            repository_->setCompleted(id, selectedDay, todayDay,
                repository_->getSettings().pastEditDays, completed);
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

