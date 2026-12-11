#pragma once

#include "MainForm.h"
#include "ReminderPopupForm.h"
#include <vcclr.h>
#include <string>

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

public ref class HabitApplicationContext sealed : ApplicationContext {
private:
    HabitTrackerApp::MainForm^ window;
    NotifyIcon^ tray;
    habit::HabitRepository* repository_ = nullptr;
    bool exiting = false;
    System::Windows::Forms::Timer^ reminderTimer;
    System::Collections::Generic::Dictionary<String^, ReminderPopupForm^>^ popups;

public:
    HabitApplicationContext() {
#ifdef _DEBUG
        String^ dataDirectory = System::IO::Path::Combine(AppDomain::CurrentDomain->BaseDirectory, L"debug-data");
#else
        String^ dataDirectory = System::IO::Path::Combine(
            Environment::GetFolderPath(Environment::SpecialFolder::LocalApplicationData), L"HabitTracker");
#endif
        System::IO::Directory::CreateDirectory(dataDirectory);
        String^ databasePath = System::IO::Path::Combine(dataDirectory, L"habits.db");
        pin_ptr<const wchar_t> pathChars = PtrToStringChars(databasePath);
        // Три попытки открыть базу: файл может быть занят при быстром перезапуске.
        for (int attempt = 0; ; ++attempt) {
            try {
                repository_ = new habit::HabitRepository(std::wstring(pathChars));
                break;
            } catch (const std::exception&) {
                if (attempt >= 2) throw;
                System::Threading::Thread::Sleep(500);
            }
        }
        window = gcnew HabitTrackerApp::MainForm(repository_);
        window->FormClosing += gcnew FormClosingEventHandler(this, &HabitApplicationContext::OnFormClosing);
        window->FormClosed += gcnew FormClosedEventHandler(this, &HabitApplicationContext::OnWindowClosed);

        tray = gcnew NotifyIcon();
        tray->Icon = SystemIcons::Application;
        tray->Text = L"Трекер привычек";
        auto menu = gcnew ContextMenuStrip();
        auto open = gcnew ToolStripMenuItem(L"Открыть");
        open->Click += gcnew EventHandler(this, &HabitApplicationContext::OnOpen);
        menu->Items->Add(open);
        auto quit = gcnew ToolStripMenuItem(L"Выход");
        quit->Click += gcnew EventHandler(this, &HabitApplicationContext::OnQuit);
        menu->Items->Add(quit);
        tray->ContextMenuStrip = menu;
        auto reminders = gcnew ToolStripMenuItem(L"Напоминания");
        reminders->Click += gcnew EventHandler(this, &HabitApplicationContext::OnReminders);
        menu->Items->Insert(1, reminders);
        tray->DoubleClick += gcnew EventHandler(this, &HabitApplicationContext::OnOpen);
        tray->Visible = true;

        MainForm = window;
        window->Show();
        popups = gcnew System::Collections::Generic::Dictionary<String^, ReminderPopupForm^>();
        reminderTimer = gcnew System::Windows::Forms::Timer();
        reminderTimer->Interval = 30000;
        reminderTimer->Tick += gcnew EventHandler(this, &HabitApplicationContext::OnReminderTick);
        reminderTimer->Start();
        CheckReminders();
    }

private:
    void OnFormClosing(Object^, FormClosingEventArgs^ eventArgs) {
        if (exiting) return;
        // По умолчанию крестик завершает приложение целиком: процессов и значка в трее не остаётся.
        if (!window->CloseToTrayEnabled()) {
            exiting = true;
            return;
        }
        eventArgs->Cancel = true;
        window->Hide();
        tray->ShowBalloonTip(3000, L"Трекер привычек", L"Приложение продолжает работать в трее.", ToolTipIcon::Info);
    }

    void OnWindowClosed(Object^, FormClosedEventArgs^) {
        exiting = true;
        if (reminderTimer != nullptr) {
            reminderTimer->Stop();
            delete reminderTimer;
            reminderTimer = nullptr;
        }
        if (popups != nullptr) {
            for each (ReminderPopupForm ^ popup in gcnew System::Collections::Generic::List<ReminderPopupForm^>(popups->Values)) {
                popup->AllowClose = true;
                popup->Close();
            }
            popups->Clear();
        }
        if (tray != nullptr) {
            tray->Visible = false;
            delete tray;
            tray = nullptr;
        }
        window = nullptr;
        if (repository_ != nullptr) {
            delete repository_;
            repository_ = nullptr;
        }
        ExitThread();
    }

    void OnOpen(Object^, EventArgs^) {
        window->RefreshVisibleData();
        window->Show();
        if (window->WindowState == FormWindowState::Minimized) window->WindowState = FormWindowState::Normal;
        window->Activate();
    }

    static std::wstring Native(String^ value) {
        pin_ptr<const wchar_t> chars = PtrToStringChars(value);
        return std::wstring(chars);
    }

    TimeZoneInfo^ SelectedZone() {
        try {
            const auto id = repository_->getSettings().timeZoneId;
            return id.empty() ? TimeZoneInfo::Local : TimeZoneInfo::FindSystemTimeZoneById(gcnew String(id.c_str()));
        } catch (Exception^) {
            return TimeZoneInfo::Local;
        }
    }

    void OnReminderTick(Object^, EventArgs^) { CheckReminders(); }

    void CheckReminders() {
        try {
            const auto nowUtc = DateTime::UtcNow;
            auto local = TimeZoneInfo::ConvertTimeFromUtc(nowUtc, SelectedZone());
            const auto today = habit::toDayNumber({local.Year,
                static_cast<unsigned>(local.Month), static_cast<unsigned>(local.Day)});
            const auto dateKey = local.ToString(L"yyyy-MM-dd", System::Globalization::CultureInfo::InvariantCulture);
            const auto items = repository_->listAll();
            for each (ReminderPopupForm ^ popup in gcnew System::Collections::Generic::List<ReminderPopupForm^>(popups->Values)) {
                bool valid = false;
                for (const auto& item : items) {
                    if (item.id != Native(popup->HabitId)) continue;
                    const auto reminder = repository_->getReminder(item.id);
                    valid = popup->DateKey == dateKey && item.active &&
                        habit::isDue(item.schedule, today) && reminder && reminder->enabled &&
                        repository_->listCompletions(item.id).count(today) == 0;
                    break;
                }
                if (!valid) DismissPopup(popup);
            }
            for (const auto& item : items) {
                if (!item.active || !habit::isDue(item.schedule, today) ||
                    repository_->listCompletions(item.id).count(today) != 0) continue;
                const auto reminder = repository_->getReminder(item.id);
                if (!reminder || !reminder->enabled) continue;
                auto id = gcnew String(item.id.c_str());
                if (popups->ContainsKey(id)) continue;
                const auto eventKey = dateKey + L"|" +
                    String::Format(L"{0:D2}:{1:D2}", reminder->hour, reminder->minute);
                bool show = false;
                if (!reminder->snoozedUntilUtc.empty() &&
                    (gcnew String(reminder->lastFiredKey.c_str()))->StartsWith(dateKey + L"|")) {
                    auto until = DateTime::Parse(gcnew String(reminder->snoozedUntilUtc.c_str()),
                        System::Globalization::CultureInfo::InvariantCulture,
                        System::Globalization::DateTimeStyles::RoundtripKind);
                    if (until <= nowUtc) {
                        repository_->clearReminderSnooze(item.id);
                        show = (nowUtc - until).TotalMinutes <= 1.0;
                    }
                } else if (local.Hour == reminder->hour && local.Minute == reminder->minute) {
                    show = repository_->markReminderFired(item.id, Native(eventKey));
                }
                if (!show) continue;
                auto popup = gcnew ReminderPopupForm(id, gcnew String(item.name.c_str()),
                    dateKey, reminder->snoozeMinutes, popups->Count);
            Theme::Apply(popup);
                popup->Completed += gcnew EventHandler(this, &HabitApplicationContext::OnPopupCompleted);
                popup->Snoozed += gcnew EventHandler(this, &HabitApplicationContext::OnPopupSnoozed);
                popups->Add(id, popup);
                popup->Show();
                UpdatePendingTitle();
                tray->ShowBalloonTip(3000, L"Пора выполнить привычку",
                    gcnew String(item.name.c_str()), ToolTipIcon::Info);
            }
        } catch (const std::exception&) {
            tray->ShowBalloonTip(3000, L"Напоминания", L"Не удалось проверить напоминания. Проверьте базу данных.", ToolTipIcon::Warning);
        } catch (Exception^) {
            tray->ShowBalloonTip(3000, L"Напоминания", L"Не удалось проверить время напоминания.", ToolTipIcon::Warning);
        }
    }

    void DismissPopup(ReminderPopupForm^ popup) {
        popups->Remove(popup->HabitId);
        popup->AllowClose = true;
        popup->Close();
        UpdatePendingTitle();
    }

    void UpdatePendingTitle() {
        window->Text = popups->Count == 0 ? L"Трекер привычек" :
            String::Format(L"Трекер привычек — напоминаний: {0}", popups->Count);
    }

    void OnPopupCompleted(Object^ sender, EventArgs^) {
        auto popup = safe_cast<ReminderPopupForm^>(sender);
        try {
            auto local = TimeZoneInfo::ConvertTimeFromUtc(DateTime::UtcNow, SelectedZone());
            if (popup->DateKey != local.ToString(L"yyyy-MM-dd",
                System::Globalization::CultureInfo::InvariantCulture)) {
                DismissPopup(popup);
                return;
            }
            auto today = habit::toDayNumber({local.Year,
                static_cast<unsigned>(local.Month), static_cast<unsigned>(local.Day)});
            bool valid = false;
            for (const auto& item : repository_->listAll()) {
                if (item.id == Native(popup->HabitId)) {
                    const auto reminder = repository_->getReminder(item.id);
                    valid = item.active && habit::isDue(item.schedule, today) &&
                        reminder && reminder->enabled;
                    break;
                }
            }
            if (!valid) { DismissPopup(popup); return; }
            repository_->setCompleted(Native(popup->HabitId), today, today,
                repository_->getSettings().pastEditDays, true);
            DismissPopup(popup);
            window->RefreshVisibleData();
        } catch (const std::exception&) {
            MessageBox::Show(popup, L"Не удалось сохранить отметку.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnPopupSnoozed(Object^ sender, EventArgs^) {
        auto popup = safe_cast<ReminderPopupForm^>(sender);
        try {
            const auto reminder = repository_->getReminder(Native(popup->HabitId));
            if (!reminder) { DismissPopup(popup); return; }
            auto until = DateTime::UtcNow.AddMinutes(reminder->snoozeMinutes).ToString(
                L"yyyy-MM-ddTHH:mm:ss.fffZ", System::Globalization::CultureInfo::InvariantCulture);
            repository_->snoozeReminder(Native(popup->HabitId), Native(until));
            DismissPopup(popup);
        } catch (const std::exception&) {
            MessageBox::Show(popup, L"Не удалось отложить напоминание.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnReminders(Object^, EventArgs^) {
        if (popups->Count == 0) { OnOpen(nullptr, EventArgs::Empty); return; }
        for each (ReminderPopupForm ^ popup in popups->Values) {
            popup->Show();
            popup->Activate();
        }
    }

    void OnQuit(Object^, EventArgs^) {
        exiting = true;
        if (window != nullptr) window->Close();
        else OnWindowClosed(nullptr, nullptr);
    }
};

} // namespace HabitTrackerApp



