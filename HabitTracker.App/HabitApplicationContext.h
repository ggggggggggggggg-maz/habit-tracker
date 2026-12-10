#pragma once

#include "MainForm.h"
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
        repository_ = new habit::HabitRepository(std::wstring(pathChars));
        window = gcnew HabitTrackerApp::MainForm(repository_);
        window->FormClosing += gcnew FormClosingEventHandler(this, &HabitApplicationContext::OnFormClosing);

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
        tray->DoubleClick += gcnew EventHandler(this, &HabitApplicationContext::OnOpen);
        tray->Visible = true;

        MainForm = window;
        window->Show();
    }

private:
    void OnFormClosing(Object^, FormClosingEventArgs^ eventArgs) {
        if (exiting) return;
        eventArgs->Cancel = true;
        window->Hide();
        tray->ShowBalloonTip(3000, L"Трекер привычек", L"Приложение продолжает работать в трее.", ToolTipIcon::Info);
    }

    void OnOpen(Object^, EventArgs^) {
        window->RefreshVisibleData();
        window->Show();
        if (window->WindowState == FormWindowState::Minimized) window->WindowState = FormWindowState::Normal;
        window->Activate();
    }

    void OnQuit(Object^, EventArgs^) {
        exiting = true;
        tray->Visible = false;
        window->Close();
        delete repository_;
        repository_ = nullptr;
        ExitThread();
    }
};

} // namespace HabitTrackerApp

