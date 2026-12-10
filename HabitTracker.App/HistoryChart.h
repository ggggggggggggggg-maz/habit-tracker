#pragma once

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

// 0: not due, 1: done, 2: missed, 3: pending today, 4: outside schedule.
public ref class HistoryChart sealed : Control {
private:
    array<int>^ days_ = gcnew array<int>(0);
    array<int>^ states_ = gcnew array<int>(0);

public:
    HistoryChart() {
        Height = 96;
        BackColor = Color::White;
        SetStyle(ControlStyles::UserPaint | ControlStyles::OptimizedDoubleBuffer |
            ControlStyles::AllPaintingInWmPaint, true);
    }

    void SetData(array<int>^ days, array<int>^ states) {
        if (days == nullptr || states == nullptr || days->Length != states->Length)
            throw gcnew ArgumentException(L"Неверные данные графика.");
        days_ = days;
        states_ = states;
        Width = Math::Max(700, 20 + days_->Length * 36);
        Invalidate();
    }

protected:
    virtual void OnPaint(PaintEventArgs^ e) override {
        Control::OnPaint(e);
        e->Graphics->Clear(Color::White);
        auto symbolFont = gcnew Drawing::Font(L"Segoe UI", 13, FontStyle::Bold);
        auto dateFont = gcnew Drawing::Font(L"Segoe UI", 8);
        for (int i = 0; i < days_->Length; ++i) {
            Color fill = Color::FromArgb(156, 163, 175);
            String^ symbol = L"–";
            if (states_[i] == 1) { fill = Color::FromArgb(22, 163, 74); symbol = L"✓"; }
            else if (states_[i] == 2) { fill = Color::FromArgb(220, 38, 38); symbol = L"×"; }
            else if (states_[i] == 3) { fill = Color::FromArgb(245, 158, 11); symbol = L"?"; }
            else if (states_[i] == 4) { fill = Color::FromArgb(124, 58, 237); symbol = L"!"; }
            const int x = 10 + i * 36;
            auto brush = gcnew SolidBrush(fill);
            e->Graphics->FillRectangle(brush, x, 12, 28, 44);
            delete brush;
            e->Graphics->DrawString(symbol, symbolFont, Brushes::White,
                static_cast<float>(x + 4), 19.0f);
            e->Graphics->DrawString(Convert::ToString(days_[i]), dateFont, Brushes::Black,
                static_cast<float>(x + 5), 64.0f);
        }
        delete symbolFont;
        delete dateFont;
    }
};

} // namespace HabitTrackerApp
