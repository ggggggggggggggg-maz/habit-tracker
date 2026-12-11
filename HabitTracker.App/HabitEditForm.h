#pragma once

#include "Theme.h"

#include "../HabitTracker.Data/HabitRepository.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

public ref class HabitEditForm sealed : Form {
private:
    TextBox^ nameBox;
    TextBox^ descriptionBox;
    ComboBox^ frequencyBox;
    CheckedListBox^ weekdayBox;
    NumericUpDown^ intervalBox;
    DateTimePicker^ startPicker;
    ComboBox^ colorBox;
    ErrorProvider^ errors;
    CheckBox^ reminderEnabled;
    DateTimePicker^ reminderTime;
    ComboBox^ snoozeBox;
    TableLayoutPanel^ layout;
    Label^ weekdayLabel;
    Label^ descriptionCounter;
    Label^ intervalLabel;

public:
    HabitEditForm() {
        Text = L"Добавить привычку";
        StartPosition = FormStartPosition::CenterParent;
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::Sizable;
        MinimizeBox = false;
        MaximizeBox = false;
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::Dpi;
        MinimumSize = Drawing::Size(510, 650);
        ClientSize = Drawing::Size(560, 680);
        BackColor = Color::FromArgb(247, 248, 252);
        Font = gcnew Drawing::Font(L"Segoe UI", 10);

        layout = gcnew TableLayoutPanel();
        layout->Dock = DockStyle::Fill;
        layout->Padding = System::Windows::Forms::Padding(18);
        layout->ColumnCount = 2;
        layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 32));
        layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 68));
        layout->RowCount = 11;
        for (int i = 0; i < 7; ++i) {
            const float rowHeight = i == 1 ? 120.0f : (i == 3 ? 136.0f : 48.0f);
            layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, rowHeight));
        }
        for (int i = 0; i < 3; ++i) layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 48));
        layout->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        Controls->Add(layout);

        nameBox = gcnew TextBox();
        nameBox->MaxLength = 100;
        nameBox->Dock = DockStyle::Fill;
        AddRow(layout, 0, L"Название", nameBox);

        descriptionBox = gcnew TextBox();
        descriptionBox->Multiline = true;
        descriptionBox->ScrollBars = ScrollBars::Vertical;
        descriptionBox->MaxLength = 400;
        descriptionBox->Dock = DockStyle::Fill;
        descriptionBox->TextChanged += gcnew EventHandler(this, &HabitEditForm::OnDescriptionChanged);
        descriptionCounter = gcnew Label();
        descriptionCounter->Dock = DockStyle::Fill;
        descriptionCounter->TextAlign = ContentAlignment::MiddleRight;
        descriptionCounter->ForeColor = Color::FromArgb(112, 115, 140);
        descriptionCounter->Text = L"0 / 400";
        auto descriptionPanel = gcnew TableLayoutPanel();
        descriptionPanel->Dock = DockStyle::Fill;
        descriptionPanel->ColumnCount = 1;
        descriptionPanel->RowCount = 2;
        descriptionPanel->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        descriptionPanel->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 20));
        descriptionPanel->Controls->Add(descriptionBox, 0, 0);
        descriptionPanel->Controls->Add(descriptionCounter, 0, 1);
        AddRow(layout, 1, L"Описание", descriptionPanel);

        frequencyBox = gcnew ComboBox();
        frequencyBox->DropDownStyle = ComboBoxStyle::DropDownList;
        frequencyBox->Items->AddRange(gcnew array<Object^>{L"Каждый день", L"Дни недели", L"Каждые N дней"});
        frequencyBox->SelectedIndex = 0;
        frequencyBox->SelectedIndexChanged += gcnew EventHandler(this, &HabitEditForm::OnFrequencyChanged);
        frequencyBox->Dock = DockStyle::Fill;
        AddRow(layout, 2, L"Частота", frequencyBox);

        weekdayBox = gcnew CheckedListBox();
        weekdayBox->CheckOnClick = true;
        weekdayBox->Items->AddRange(gcnew array<Object^>{L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб", L"Вс"});
        weekdayBox->Dock = DockStyle::Fill;
        weekdayLabel = AddRow(layout, 3, L"Дни недели", weekdayBox);

        intervalBox = gcnew NumericUpDown();
        intervalBox->Minimum = 1;
        intervalBox->Maximum = Decimal(Int32::MaxValue);
        intervalBox->Value = 2;
        intervalBox->Dock = DockStyle::Fill;
        intervalLabel = AddRow(layout, 4, L"Интервал, дней", intervalBox);

        startPicker = gcnew DateTimePicker();
        startPicker->Format = DateTimePickerFormat::Short;
        startPicker->Value = DateTime::Today;
        startPicker->Dock = DockStyle::Fill;
        AddRow(layout, 5, L"Дата начала", startPicker);

        colorBox = gcnew ComboBox();
        colorBox->DropDownStyle = ComboBoxStyle::DropDownList;
        colorBox->Items->AddRange(gcnew array<Object^>{L"Фиолетовый", L"Синий", L"Зелёный", L"Оранжевый"});
        colorBox->SelectedIndex = 0;
        colorBox->Dock = DockStyle::Fill;
        AddRow(layout, 6, L"Цвет", colorBox);

        auto buttons = gcnew FlowLayoutPanel();
        buttons->Dock = DockStyle::Fill;
        buttons->FlowDirection = FlowDirection::RightToLeft;
        auto save = gcnew Button();
        save->Text = L"Сохранить";
        save->Width = 110;
        save->Click += gcnew EventHandler(this, &HabitEditForm::OnSave);
        buttons->Controls->Add(save);
        auto cancel = gcnew Button();
        cancel->Text = L"Отмена";
        cancel->Width = 100;
        cancel->DialogResult = System::Windows::Forms::DialogResult::Cancel;
        buttons->Controls->Add(cancel);
        reminderEnabled = gcnew CheckBox();
        reminderEnabled->Text = L"Напоминать";
        reminderEnabled->Dock = DockStyle::Fill;
        reminderEnabled->CheckedChanged += gcnew EventHandler(this, &HabitEditForm::OnReminderChanged);
        layout->Controls->Add(reminderEnabled, 1, 7);
        reminderTime = gcnew DateTimePicker();
        reminderTime->Format = DateTimePickerFormat::Custom;
        reminderTime->CustomFormat = L"HH:mm";
        reminderTime->ShowUpDown = true;
        reminderTime->Value = DateTime::Today.AddHours(9);
        reminderTime->Dock = DockStyle::Fill;
        AddRow(layout, 8, L"Время", reminderTime);
        snoozeBox = gcnew ComboBox();
        snoozeBox->DropDownStyle = ComboBoxStyle::DropDownList;
        snoozeBox->Items->AddRange(gcnew array<Object^>{L"5 минут", L"10 минут", L"15 минут", L"30 минут"});
        snoozeBox->SelectedIndex = 1;
        snoozeBox->Dock = DockStyle::Fill;
        AddRow(layout, 9, L"Отложить на", snoozeBox);
        layout->Controls->Add(buttons, 1, 10);
        AcceptButton = save;
        CancelButton = cancel;

        errors = gcnew ErrorProvider();
        errors->ContainerControl = this;
        OnFrequencyChanged(nullptr, EventArgs::Empty);
        OnReminderChanged(nullptr, EventArgs::Empty);
    }

    property String^ HabitName { String^ get() { return nameBox->Text->Trim(); } }
    property String^ Description { String^ get() { return descriptionBox->Text->Trim(); } }
    property int FrequencyIndex { int get() { return frequencyBox->SelectedIndex; } }
    property int WeekdayMask {
        int get() {
            int mask = 0;
            for (int i = 0; i < 7; ++i) if (weekdayBox->GetItemChecked(i)) mask |= 1 << i;
            return mask;
        }
    }
    property int IntervalDays { int get() { return Decimal::ToInt32(intervalBox->Value); } }
    property DateTime StartDate { DateTime get() { return startPicker->Value.Date; } }
    property bool ReminderEnabled { bool get() { return reminderEnabled->Checked; } }
    property int ReminderHour { int get() { return reminderTime->Value.Hour; } }
    property int ReminderMinute { int get() { return reminderTime->Value.Minute; } }
    property int SnoozeMinutes { int get() {
        switch (snoozeBox->SelectedIndex) {
        case 0: return 5; case 2: return 15; case 3: return 30; default: return 10;
        }
    } }
    property String^ ColorHex {
        String^ get() {
            switch (colorBox->SelectedIndex) {
            case 1: return L"#2563EB";
            case 2: return L"#16A34A";
            case 3: return L"#EA580C";
            default: return L"#4F46E5";
            }
        }
    }

    void SetDefaultStartDate(DateTime date) { startPicker->Value = date.Date; }
    void LoadReminder(const habit::ReminderRecord& reminder) {
        reminderEnabled->Checked = reminder.enabled;
        reminderTime->Value = DateTime::Today.AddHours(reminder.hour).AddMinutes(reminder.minute);
        array<int>^ values = {5, 10, 15, 30};
        for (int i = 0; i < values->Length; ++i) if (values[i] == reminder.snoozeMinutes) snoozeBox->SelectedIndex = i;
    }

    void LoadHabit(const habit::HabitRecord& habit) {
        Text = L"Изменить привычку";
        nameBox->Text = gcnew String(habit.name.c_str());
        descriptionBox->Text = gcnew String(habit.description.c_str());
        frequencyBox->SelectedIndex = static_cast<int>(habit.schedule.frequency);
        for (int i = 0; i < 7; ++i) {
            weekdayBox->SetItemChecked(i, (habit.schedule.weekdaysMask & (1 << i)) != 0);
        }
        intervalBox->Value = Math::Min(intervalBox->Maximum,
            Math::Max(intervalBox->Minimum, Decimal(habit.schedule.intervalDays)));
        const auto start = habit::fromDayNumber(habit.schedule.start);
        startPicker->Value = DateTime(start.year, start.month, start.day);
        if (habit.color == L"#2563EB") colorBox->SelectedIndex = 1;
        else if (habit.color == L"#16A34A") colorBox->SelectedIndex = 2;
        else if (habit.color == L"#EA580C") colorBox->SelectedIndex = 3;
        else colorBox->SelectedIndex = 0;
    }

private:
    static Label^ AddRow(TableLayoutPanel^ layout, int row, String^ title, Control^ control) {
        auto label = gcnew Label();
        label->Text = title;
        label->Dock = DockStyle::Fill;
        label->TextAlign = ContentAlignment::MiddleLeft;
        layout->Controls->Add(label, 0, row);
        layout->Controls->Add(control, 1, row);
        return label;
    }

    // Показываем только те поля, которые нужны выбранному режиму частоты.
    void OnFrequencyChanged(Object^, EventArgs^) {
        const bool weekly = frequencyBox->SelectedIndex == 1;
        const bool interval = frequencyBox->SelectedIndex == 2;
        if (weekdayLabel != nullptr) weekdayLabel->Visible = weekly;
        weekdayBox->Visible = weekly;
        if (intervalLabel != nullptr) intervalLabel->Visible = interval;
        intervalBox->Visible = interval;
        weekdayBox->Enabled = weekly;
        intervalBox->Enabled = interval;
        if (layout != nullptr) {
            layout->RowStyles[3]->Height = weekly ? 136.0f : 0.0f;
            layout->RowStyles[4]->Height = interval ? 48.0f : 0.0f;
        }
    }
    void OnDescriptionChanged(Object^, EventArgs^) {
        if (descriptionCounter != nullptr)
            descriptionCounter->Text = String::Format(L"{0} / {1}", descriptionBox->TextLength, descriptionBox->MaxLength);
    }

    void OnReminderChanged(Object^, EventArgs^) {
        reminderTime->Enabled = reminderEnabled->Checked;
        snoozeBox->Enabled = reminderEnabled->Checked;
    }

    void OnSave(Object^, EventArgs^) {
        errors->Clear();
        if (String::IsNullOrWhiteSpace(HabitName)) {
            errors->SetError(nameBox, L"Введите название привычки.");
            nameBox->Focus();
            return;
        }
        if (FrequencyIndex == 1 && WeekdayMask == 0) {
            errors->SetError(weekdayBox, L"Выберите хотя бы один день.");
            weekdayBox->Focus();
            return;
        }
        DialogResult = System::Windows::Forms::DialogResult::OK;
        Close();
    }
};

} // namespace HabitTrackerApp




