#include "HabitApplicationContext.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThreadAttribute]
extern "C" int __stdcall WinMain(void*, void*, char*, int) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    Application::Run(gcnew HabitTrackerApp::HabitApplicationContext());
    return 0;
}

