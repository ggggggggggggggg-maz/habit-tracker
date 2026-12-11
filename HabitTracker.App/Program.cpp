#include "HabitApplicationContext.h"
#include <exception>

using namespace System;
using namespace System::Windows::Forms;

[STAThreadAttribute]
extern "C" int __stdcall WinMain(void*, void*, char*, int) {
    bool firstInstance = false;
    auto singleInstance = gcnew System::Threading::Mutex(true,
        L"Local\\HabitTracker.CppCli.SingleInstance", firstInstance);
    if (!firstInstance) {
        MessageBox::Show(L"Трекер привычек уже запущен. Проверьте значок в трее.",
            L"Трекер привычек", MessageBoxButtons::OK, MessageBoxIcon::Information);
        return 0;
    }
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    try {
        Application::Run(gcnew HabitTrackerApp::HabitApplicationContext());
    } catch (const std::exception&) {
        MessageBox::Show(L"Не удалось запустить приложение. Проверьте доступность папки данных.",
            L"Трекер привычек", MessageBoxButtons::OK, MessageBoxIcon::Error);
        singleInstance->ReleaseMutex();
        delete singleInstance;
        return 1;
    } catch (Exception^) {
        MessageBox::Show(L"Не удалось запустить приложение.",
            L"Трекер привычек", MessageBoxButtons::OK, MessageBoxIcon::Error);
        singleInstance->ReleaseMutex();
        delete singleInstance;
        return 1;
    }
    singleInstance->ReleaseMutex();
    delete singleInstance;
    return 0;
}

