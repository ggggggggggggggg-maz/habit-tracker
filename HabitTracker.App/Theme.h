#pragma once

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

// Доступ к uxtheme: без него полоса вкладок рисуется светлой даже в тёмной теме.
private ref class NativeTheme abstract sealed {
public:
    [System::Runtime::InteropServices::DllImport("uxtheme.dll", CharSet = System::Runtime::InteropServices::CharSet::Unicode)]
    static int SetWindowTheme(IntPtr handle, String^ appName, String^ idList);
};

// Светлая и тёмная темы: цвета берутся из палитры, Apply перекрашивает форму в любую сторону.
public ref class Theme sealed {
public:
    static bool Dark = false;

    // Системная тема Windows: 0 в AppsUseLightTheme означает тёмное оформление.
    static bool SystemPrefersDark() {
        try {
            auto key = Microsoft::Win32::Registry::CurrentUser->OpenSubKey(
                L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize");
            if (key != nullptr) {
                auto value = key->GetValue(L"AppsUseLightTheme");
                delete key;
                if (value != nullptr) return Convert::ToInt32(value) == 0;
            }
        } catch (Exception^) {
        }
        return false;
    }

    static Color Page() { return Dark ? Color::FromArgb(30, 31, 36) : Color::FromArgb(243, 244, 250); }
    static Color Surface() { return Dark ? Color::FromArgb(37, 39, 45) : Color::White; }
    static Color SurfaceAlt() { return Dark ? Color::FromArgb(42, 44, 51) : Color::FromArgb(249, 249, 253); }
    static Color Header() { return Dark ? Color::FromArgb(37, 38, 48) : Color::FromArgb(45, 37, 100); }
    static Color HeaderAccent() { return Dark ? Color::FromArgb(49, 51, 64) : Color::FromArgb(58, 49, 120); }
    static Color Text() { return Dark ? Color::FromArgb(208, 211, 218) : Color::FromArgb(31, 41, 55); }
    static Color Muted() { return Dark ? Color::FromArgb(150, 154, 163) : Color::FromArgb(90, 100, 115); }
    static Color Border() { return Dark ? Color::FromArgb(58, 61, 70) : Color::FromArgb(214, 216, 232); }
    static Color Accent() { return Dark ? Color::FromArgb(96, 99, 143) : Color::FromArgb(79, 70, 229); }
    static Color AccentInk() { return Dark ? Color::FromArgb(172, 176, 208) : Color::FromArgb(67, 56, 202); }
    static Color OK() { return Dark ? Color::FromArgb(134, 178, 148) : Color::FromArgb(22, 101, 52); }
    static Color Warn() { return Dark ? Color::FromArgb(196, 161, 116) : Color::FromArgb(194, 65, 12); }
    static Color Danger() { return Dark ? Color::FromArgb(188, 128, 128) : Color::FromArgb(185, 28, 48); }

    // Известные светлые цвета переводятся в тёмные аналоги, остальные остаются как есть.
    static Color Map(Color color) {
        if (!Dark) return color;
        const int argb = color.ToArgb() & 0xFFFFFF;
        if (argb == 0x000000) return Text();
        switch (argb) {
            case 0xF3F4FA: return Page();
            case 0xFFFFFF: return Surface();
            case 0xF9F9FD: return SurfaceAlt();
            case 0xF7F8FA: return SurfaceAlt();
            case 0xF7F8FC: return SurfaceAlt();
            case 0xF0F0F0: return Page();
            case 0xE9E8F7: return Color::FromArgb(47, 49, 57);
            case 0x2D2564: return Header();
            case 0x3A3178: return HeaderAccent();
            case 0x2F3B8F: return Color::FromArgb(49, 44, 116);
            case 0x4F46E5: return Accent();
            case 0x4338CA: return AccentInk();
            case 0x515269: return Muted();
            case 0x1F2937: return Text();
            case 0x415B5A: return Muted();
            case 0x4B5563: return Muted();
            case 0x5A6473: return Muted();
            case 0x70738C: return Muted();
            case 0x788191: return Muted();
            case 0x9CA3AF: return Muted();
            case 0xD6D8E8: return Border();
            case 0x34305D: return Color::FromArgb(216, 222, 233);
            case 0x166534: return OK();
            case 0xC2410C: return Warn();
            case 0x16A34A: return OK();
            case 0xDC2626: return Danger();
            case 0xB91C30: return Danger();
            case 0x991B1B: return Color::FromArgb(252, 165, 165);
            case 0xF59E0B: return Color::FromArgb(251, 191, 36);
            case 0x7C3AED: return Color::FromArgb(167, 139, 250);
            case 0xD2CCF5: return Color::FromArgb(199, 204, 240);
            default: return color;
        }
    }

    // Перекрашивает форму и все вложенные элементы в текущую тему.
    static void Apply(Control^ root) {
        if (root == nullptr) return;
        ApplyOne(root);

        ListView^ list = dynamic_cast<ListView^>(root);
        if (list != nullptr) {
            list->BackColor = Dark ? Surface() : Color::White;
            list->ForeColor = Dark ? Text() : SystemColors::WindowText;
            if (Dark && !list->OwnerDraw) {
                list->OwnerDraw = true;
                list->DrawColumnHeader += gcnew DrawListViewColumnHeaderEventHandler(&Theme::OnDrawHeader);
                list->DrawItem += gcnew DrawListViewItemEventHandler(&Theme::OnDrawItemDefault);
            } else if (!Dark) {
                list->OwnerDraw = false;
            }
        }

        ComboBox^ combo = dynamic_cast<ComboBox^>(root);
        if (combo != nullptr) {
            if (Dark) {
                combo->FlatStyle = FlatStyle::Flat;
                combo->BackColor = SurfaceAlt();
                combo->ForeColor = Text();
            } else {
                combo->BackColor = SystemColors::Window;
                combo->ForeColor = SystemColors::WindowText;
            }
        }

        TextBox^ textBox = dynamic_cast<TextBox^>(root);
        if (textBox != nullptr) {
            if (Dark) {
                textBox->BackColor = SurfaceAlt();
                textBox->ForeColor = Text();
            } else {
                textBox->BackColor = SystemColors::Window;
                textBox->ForeColor = SystemColors::WindowText;
            }
        }

        NumericUpDown^ number = dynamic_cast<NumericUpDown^>(root);
        if (number != nullptr) {
            number->BackColor = Dark ? SurfaceAlt() : SystemColors::Window;
            number->ForeColor = Dark ? Text() : SystemColors::WindowText;
        }

        Button^ button = dynamic_cast<Button^>(root);
        if (button != nullptr) {
            button->FlatAppearance->BorderColor = Dark ? Border() : Color::FromArgb(214, 216, 232);
            button->FlatAppearance->MouseOverBackColor = Dark ? Color::FromArgb(52, 55, 66) : Color::FromArgb(238, 239, 248);
            button->FlatAppearance->MouseDownBackColor = Dark ? Color::FromArgb(62, 65, 78) : Color::FromArgb(226, 228, 242);
        }

        TabControl^ tabs = dynamic_cast<TabControl^>(root);
        if (tabs != nullptr) {
            NativeTheme::SetWindowTheme(tabs->Handle, Dark ? L"DarkMode_Explorer" : (String^)nullptr, nullptr);
            tabs->BackColor = Dark ? Page() : Color::White;
            tabs->Invalidate();
        }

        for each (Control ^ child in root->Controls) Apply(child);
    }

    static void OnDrawItemDefault(Object^, DrawListViewItemEventArgs^ e) {
        e->DrawDefault = true;
    }

    // Заголовки колонок рисуем сами: системный стиль в тёмной теме остаётся светлым.
    static void OnDrawHeader(Object^, DrawListViewColumnHeaderEventArgs^ e) {
        auto background = gcnew SolidBrush(SurfaceAlt());
        e->Graphics->FillRectangle(background, e->Bounds);
        delete background;
        auto pen = gcnew Pen(Border());
        e->Graphics->DrawLine(pen, e->Bounds.Left, e->Bounds.Bottom - 1, e->Bounds.Right, e->Bounds.Bottom - 1);
        delete pen;
        auto area = Rectangle(e->Bounds.X + 8, e->Bounds.Y, e->Bounds.Width - 12, e->Bounds.Height);
        TextRenderer::DrawText(e->Graphics, e->Header->Text, SystemFonts::DefaultFont, area, Muted(),
            TextFormatFlags::VerticalCenter | TextFormatFlags::Left | TextFormatFlags::EndEllipsis);
    }

private:
    static System::Collections::Generic::Dictionary<Control^, array<Color>^>^ originals = nullptr;

    // Исходные цвета запоминаем один раз, чтобы тема переключалась в обе стороны без перезапуска.
    static void ApplyOne(Control^ control) {
        if (originals == nullptr) originals = gcnew System::Collections::Generic::Dictionary<Control^, array<Color>^>();
        if (!originals->ContainsKey(control)) {
            originals[control] = gcnew array<Color>{control->BackColor, control->ForeColor};
        }
        auto saved = originals[control];
        if (Dark) {
            control->BackColor = Map(saved[0]);
            control->ForeColor = (saved[1].ToArgb() & 0xFFFFFF) == 0xFFFFFF ? Color::White : Map(saved[1]);
        } else {
            control->BackColor = saved[0];
            control->ForeColor = saved[1];
        }
    }
};

} // namespace HabitTrackerApp


