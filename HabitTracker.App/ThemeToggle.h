#pragma once

#include "Theme.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

// Переключатель темы: дорожка с кружком, состояние — Checked.
public ref class ThemeToggle sealed : Control {
private:
    bool checked_ = false;

public:
    EventHandler^ CheckedChanged;

    ThemeToggle() {
        SetStyle(ControlStyles::UserPaint | ControlStyles::AllPaintingInWmPaint |
                 ControlStyles::OptimizedDoubleBuffer | ControlStyles::ResizeRedraw, true);
        Width = 52;
        Height = 26;
        Cursor = Cursors::Hand;
        TabStop = true;
    }

    property bool Checked {
        bool get() { return checked_; }
        void set(bool value) {
            if (checked_ == value) return;
            checked_ = value;
            Invalidate();
            if (CheckedChanged != nullptr) CheckedChanged(this, EventArgs::Empty);
        }
    }

protected:
    virtual void OnPaint(PaintEventArgs^ e) override {
        e->Graphics->SmoothingMode = SmoothingMode::AntiAlias;
        const int padding = 2;
        auto track = Rectangle(padding, padding, Width - padding * 2, Height - padding * 2);
        const int radius = track.Height / 2;
        auto path = gcnew GraphicsPath();
        path->AddArc(track.X, track.Y, radius * 2, radius * 2, 180, 90);
        path->AddArc(track.Right - radius * 2, track.Y, radius * 2, radius * 2, 270, 90);
        path->AddArc(track.Right - radius * 2, track.Bottom - radius * 2, radius * 2, radius * 2, 0, 90);
        path->AddArc(track.X, track.Bottom - radius * 2, radius * 2, radius * 2, 90, 90);
        path->CloseFigure();

        auto trackBrush = gcnew SolidBrush(checked_
            ? (Theme::Dark ? Color::FromArgb(120, 124, 168) : Theme::Accent())
            : (Theme::Dark ? Color::FromArgb(74, 78, 90) : Color::FromArgb(203, 206, 220)));
        e->Graphics->FillPath(trackBrush, path);
        delete trackBrush;
        delete path;

        const int knobSize = track.Height - 6;
        const int knobX = checked_ ? track.Right - knobSize - 3 : track.X + 3;
        auto knobBrush = gcnew SolidBrush(Color::FromArgb(244, 245, 248));
        e->Graphics->FillEllipse(knobBrush, knobX, track.Y + 3, knobSize, knobSize);
        delete knobBrush;
    }

    virtual void OnClick(EventArgs^ e) override {
        Checked = !Checked;
        Control::OnClick(e);
    }

    virtual void OnKeyDown(KeyEventArgs^ e) override {
        if (e->KeyCode == Keys::Space || e->KeyCode == Keys::Enter) {
            Checked = !Checked;
            e->Handled = true;
            return;
        }
        Control::OnKeyDown(e);
    }
};

} // namespace HabitTrackerApp

