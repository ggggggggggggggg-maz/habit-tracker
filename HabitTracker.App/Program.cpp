#include "HabitApplicationContext.h"
#include <exception>

using namespace System;
using namespace System::Windows::Forms;

// Ошибку запуска пишем рядом с базой, чтобы причину было видно без отладчика.
static void LogStartupError(String^ details) {
    try {
        auto folder = IO::Path::Combine(
            Environment::GetFolderPath(Environment::SpecialFolder::LocalApplicationData), L"HabitTracker");
        IO::Directory::CreateDirectory(folder);
        auto file = IO::Path::Combine(folder, L"startup-error.log");
        auto line = DateTime::Now.ToString(L"yyyy-MM-dd HH:mm:ss") + L"  " + details + Environment::NewLine;
        IO::File::AppendAllText(file, line, System::Text::Encoding::UTF8);
    } catch (Exception^) {
        // Если лог записать не удалось, показываем сообщение без ссылки на файл.
    }
}

[STAThreadAttribute]
extern "C" int __stdcall WinMain(void*, void*, char*, int) {
    // Ждём мьютекс явно: если прошлый процесс завершили принудительно через диспетчер задач,
    // мьютекс считается брошенным, и приложение всё равно должно запуститься.
    auto singleInstance = gcnew System::Threading::Mutex(false, L"Local\\HabitTracker.CppCli.SingleInstance");
    bool owned = false;
    try {
        owned = singleInstance->WaitOne(0);
    } catch (System::Threading::AbandonedMutexException^) {
        owned = true;
    }
    if (!owned) {
        MessageBox::Show(L"Трекер привычек уже запущен. Проверьте значок в трее.",
            L"Трекер привычек", MessageBoxButtons::OK, MessageBoxIcon::Information);
        return 0;
    }

    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    int exitCode = 0;
    try {
        Application::Run(gcnew HabitTrackerApp::HabitApplicationContext());
    } catch (const std::exception& error) {
        String^ details = gcnew String(error.what());
        LogStartupError(details);
        MessageBox::Show(L"Не удалось запустить приложение. Проверьте доступность папки данных.\r\n\r\n"
                         L"Подробности записаны в файл startup-error.log рядом с базой.",
            L"Трекер привычек", MessageBoxButtons::OK, MessageBoxIcon::Error);
        exitCode = 1;
    } catch (Exception^ error) {
        LogStartupError(error->ToString());
        MessageBox::Show(L"Не удалось запустить приложение.\r\n\r\n" + error->Message,
            L"Трекер привычек", MessageBoxButtons::OK, MessageBoxIcon::Error);
        exitCode = 1;
    }
    try {
        singleInstance->ReleaseMutex();
    } catch (Exception^) {
    }
    delete singleInstance;
    return exitCode;
}

