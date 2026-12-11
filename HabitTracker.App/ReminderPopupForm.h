#pragma once

#include "Theme.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

public ref class ReminderPopupForm sealed : Form {
public:
    event EventHandler^ Completed;
    event EventHandler^ Snoozed;
    property String^ HabitId;
    property String^ DateKey;
    property bool AllowClose;

    ReminderPopupForm(String^ habitId, String^ habitName, String^ dateKey,
        int snoozeMinutes, int stackIndex) {
        HabitId = habitId;
        DateKey = dateKey;
        Text = L"Напоминание о привычке";
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        StartPosition = FormStartPosition::Manual;
        ShowInTaskbar = true;
        TopMost = true;
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::Dpi;
        ClientSize = Drawing::Size(340, 160);
        BackColor = Color::White;
        Font = gcnew Drawing::Font(L"Segoe UI", 10);
        auto area = gcnew TableLayoutPanel();
        area->Dock = DockStyle::Fill;
        area->Padding = System::Windows::Forms::Padding(16);
        area->RowCount = 3;
        area->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 32));
        area->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        area->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 42));
        Controls->Add(area);
        auto title = gcnew Label();
        title->Text = L"Пора выполнить привычку";
        title->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
        title->ForeColor = Color::FromArgb(45, 37, 100);
        title->Dock = DockStyle::Fill;
        area->Controls->Add(title, 0, 0);
        auto name = gcnew Label();
        name->Text = habitName;
        name->Dock = DockStyle::Fill;
        name->AutoEllipsis = true;
        area->Controls->Add(name, 0, 1);
        auto buttons = gcnew FlowLayoutPanel();
        buttons->Dock = DockStyle::Fill;
        buttons->FlowDirection = FlowDirection::RightToLeft;
        auto done = gcnew Button();
        done->Text = L"Выполнено";
        done->Width = 115;
        done->Height = 32;
        done->FlatStyle = FlatStyle::Flat;
        done->FlatAppearance->BorderSize = 0;
        done->BackColor = Color::FromArgb(79, 70, 229);
        done->ForeColor = Color::White;
        done->Click += gcnew EventHandler(this, &ReminderPopupForm::OnCompleted);
        buttons->Controls->Add(done);
        auto later = gcnew Button();
        later->Text = String::Format(L"Через {0} мин", snoozeMinutes);
        later->Width = 125;
        later->Height = 32;
        later->Click += gcnew EventHandler(this, &ReminderPopupForm::OnSnoozed);
        buttons->Controls->Add(later);
        area->Controls->Add(buttons, 0, 2);
        auto bounds = Screen::PrimaryScreen->WorkingArea;
        const int rows = Math::Max(1, (bounds.Height - 32) / (Height + 10));
        const int row = stackIndex % rows;
        const int column = stackIndex / rows;
        Location = Point(bounds.Right - Width - 16 - column * (Width + 10),
            bounds.Bottom - Height - 16 - row * (Height + 10));
        FormClosing += gcnew FormClosingEventHandler(this, &ReminderPopupForm::OnFormClosing);
    }

private:
    void OnCompleted(Object^, EventArgs^) { Completed(this, EventArgs::Empty); }
    void OnSnoozed(Object^, EventArgs^) { Snoozed(this, EventArgs::Empty); }
    void OnFormClosing(Object^, FormClosingEventArgs^ args) {
        if (!AllowClose && args->CloseReason == CloseReason::UserClosing) {
            args->Cancel = true;
            Hide();
        }
    }
};

} // namespace HabitTrackerApp

