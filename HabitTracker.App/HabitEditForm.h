#pragma once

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

public:
    HabitEditForm() {
        Text = L"Добавить привычку";
        StartPosition = FormStartPosition::CenterParent;
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        MinimizeBox = false;
        MaximizeBox = false;
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::Dpi;
        ClientSize = Drawing::Size(500, 530);

        auto layout = gcnew TableLayoutPanel();
        layout->Dock = DockStyle::Fill;
        layout->Padding = System::Windows::Forms::Padding(18);
        layout->ColumnCount = 2;
        layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Absolute, 140));
        layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100));
        layout->RowCount = 8;
        for (int i = 0; i < 7; ++i) layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, i == 3 ? 136.0f : 48.0f));
        layout->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        Controls->Add(layout);

        nameBox = gcnew TextBox();
        nameBox->MaxLength = 100;
        nameBox->Dock = DockStyle::Fill;
        AddRow(layout, 0, L"Название", nameBox);

        descriptionBox = gcnew TextBox();
        descriptionBox->Dock = DockStyle::Fill;
        AddRow(layout, 1, L"Описание", descriptionBox);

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
        AddRow(layout, 3, L"Дни недели", weekdayBox);

        intervalBox = gcnew NumericUpDown();
        intervalBox->Minimum = 1;
        intervalBox->Maximum = Decimal(Int32::MaxValue);
        intervalBox->Value = 2;
        intervalBox->Dock = DockStyle::Fill;
        AddRow(layout, 4, L"Интервал, дней", intervalBox);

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
        layout->Controls->Add(buttons, 1, 7);
        AcceptButton = save;
        CancelButton = cancel;

        errors = gcnew ErrorProvider();
        errors->ContainerControl = this;
        OnFrequencyChanged(nullptr, EventArgs::Empty);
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
    static void AddRow(TableLayoutPanel^ layout, int row, String^ title, Control^ control) {
        auto label = gcnew Label();
        label->Text = title;
        label->Dock = DockStyle::Fill;
        label->TextAlign = ContentAlignment::MiddleLeft;
        layout->Controls->Add(label, 0, row);
        layout->Controls->Add(control, 1, row);
    }

    void OnFrequencyChanged(Object^, EventArgs^) {
        weekdayBox->Enabled = frequencyBox->SelectedIndex == 1;
        intervalBox->Enabled = frequencyBox->SelectedIndex == 2;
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

