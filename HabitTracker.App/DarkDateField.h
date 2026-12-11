#pragma once

#include "Theme.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

// Поле даты в цветах темы: системный DateTimePicker в тёмной теме рисуется белым.
public ref class DarkDateField sealed : UserControl {
private:
    Button^ button;
    Form^ popup;
    MonthCalendar^ calendar;
    DateTime current = DateTime::Today;
    DateTime minDate = DateTime(1753, 1, 1);
    DateTime maxDate = DateTime(9998, 12, 31);

public:
    EventHandler^ ValueChanged;

    DarkDateField() {
        SetStyle(ControlStyles::SupportsTransparentBackColor, true);
        Width = 125;
        Height = 26;
        MinimumSize = Drawing::Size(90, 24);
        BackColor = Color::Transparent;

        button = gcnew Button();
        button->FlatStyle = FlatStyle::Flat;
        button->FlatAppearance->BorderSize = 0;
        button->FlatAppearance->BorderColor = Theme::Border();
        button->FlatAppearance->MouseOverBackColor = Theme::Dark ? Color::FromArgb(52, 55, 65) : Color::FromArgb(238, 239, 248);
        button->Dock = DockStyle::Fill;
        button->TextAlign = ContentAlignment::MiddleLeft;
        button->Padding = System::Windows::Forms::Padding(8, 0, 0, 0);
        button->Cursor = Cursors::Hand;
        button->Click += gcnew EventHandler(this, &DarkDateField::OnOpen);
        button->BackColor = Theme::Dark ? Theme::SurfaceAlt() : Color::White;
        button->ForeColor = Theme::Text();
        Controls->Add(button);
        UpdateText();
    }

    // Перекраска при смене темы на ходу.
    void RefreshTheme() {
        button->BackColor = Theme::Dark ? Theme::SurfaceAlt() : Color::White;
        button->ForeColor = Theme::Dark ? Theme::Text() : Color::FromArgb(31, 41, 55);
        button->FlatAppearance->BorderColor = Theme::Border();
        button->FlatAppearance->MouseOverBackColor = Theme::Dark ? Color::FromArgb(52, 55, 65) : Color::FromArgb(238, 239, 248);
        Invalidate();
    }

    property DateTime Value {
        DateTime get() { return current; }
        void set(DateTime value) {
            auto normalized = value.Date;
            if (normalized < minDate) normalized = minDate;
            if (normalized > maxDate) normalized = maxDate;
            if (normalized == current) return;
            current = normalized;
            UpdateText();
            if (ValueChanged != nullptr) ValueChanged(this, EventArgs::Empty);
        }
    }

    property DateTime MinDate {
        DateTime get() { return minDate; }
        void set(DateTime value) { minDate = value.Date; }
    }

    property DateTime MaxDate {
        DateTime get() { return maxDate; }
        void set(DateTime value) { maxDate = value.Date; }
    }

private:
    void UpdateText() {
        auto text = current.ToString(L"dd.MM.yyyy") + L"  ▾";
        if (button->Text != text) button->Text = text;
    }

    void OnOpen(Object^, EventArgs^) {
        if (popup != nullptr) {
            popup->Close();
            return;
        }
        popup = gcnew Form();
        popup->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
        popup->ShowInTaskbar = false;
        popup->StartPosition = FormStartPosition::Manual;
        popup->BackColor = Theme::Dark ? Theme::Surface() : Color::White;
        popup->Padding = System::Windows::Forms::Padding(2);

        calendar = gcnew MonthCalendar();
        calendar->MaxSelectionCount = 1;
        calendar->ShowToday = true;
        calendar->BackColor = Theme::Dark ? Theme::Surface() : Color::White;
        calendar->ForeColor = Theme::Text();
        calendar->TitleBackColor = Theme::Dark ? Theme::Header() : Color::FromArgb(45, 37, 100);
        calendar->TitleForeColor = Theme::Dark ? Theme::Text() : Color::White;
        calendar->TrailingForeColor = Theme::Muted();
        calendar->DateSelected += gcnew DateRangeEventHandler(this, &DarkDateField::OnDatePicked);
        if (current >= minDate && current <= maxDate) calendar->SetDate(current);
        popup->Controls->Add(calendar);
        popup->ClientSize = calendar->Size;

        const Point origin = PointToScreen(Point(0, Height + 2));
        popup->Location = origin;
        popup->Deactivate += gcnew EventHandler(this, &DarkDateField::OnPopupDeactivated);
        popup->FormClosed += gcnew FormClosedEventHandler(this, &DarkDateField::OnPopupFormClosed);
        popup->Show(this);
    }

    void OnDatePicked(Object^, DateRangeEventArgs^ e) {
        Value = e->Start;
        if (popup != nullptr) popup->Close();
    }

    void OnPopupDeactivated(Object^, EventArgs^) {
        if (popup != nullptr) popup->Close();
    }

    void OnPopupFormClosed(Object^, FormClosedEventArgs^) {
        popup = nullptr;
        calendar = nullptr;
    }
};

} // namespace HabitTrackerApp




