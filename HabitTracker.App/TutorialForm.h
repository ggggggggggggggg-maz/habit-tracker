#pragma once

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

// Короткое обучение: четыре шага с пояснением, как отмечать привычки и где смотреть прогресс.
public ref class TutorialForm sealed : Form {
private:
    Label^ heading;
    Label^ bodyText;
    Label^ counter;
    Button^ backButton;
    Button^ nextButton;
    int current = 0;
    array<String^>^ titles;
    array<String^>^ texts;

public:
    // Номер шага, на который перешёл пользователь: главное окно переключает вкладку.
    Action<int>^ StepChanged;

    property int CurrentStep {
        int get() { return current; }
    }

    TutorialForm() {
        Text = L"Обучение";
        StartPosition = FormStartPosition::Manual;
        ClientSize = Drawing::Size(520, 430);
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedToolWindow;
        MaximizeBox = false;
        MinimizeBox = false;
        ShowInTaskbar = false;
        TopMost = false;
        BackColor = Color::FromArgb(243, 244, 250);
        Font = gcnew Drawing::Font(L"Segoe UI", 10);

        titles = gcnew array<String^>{
            L"Отмечайте выполнение",
            L"Следите за прогрессом",
            L"Настройте напоминания",
            L"Сворачивайте в трей",
        };
        texts = gcnew array<String^>{
            L"На вкладке «Сегодня» двойной щелчок по строке ставит отметку, ещё один двойной щелчок — снимает.\r\n\r\n"
            L"Те же действия есть на кнопках «Отметить» и «Снять отметку». Повторная отметка не создаёт дубль за день.",
            L"Над списком видно «Выполнено 2 из 5 · 40%» — сколько привычек закрыто на выбранную дату.\r\n\r\n"
            L"Колонка «Неделя» показывает результат за последние 7 дней, а в карточке привычки — полная история по дням "
            L"и итог за всё время.",
            L"В форме привычки включите «Напоминать», выберите время и интервал откладывания.\r\n\r\n"
            L"В ожидаемый день приходит небольшое окно с названием привычки и кнопками «Выполнено» и «Через N минут».",
            L"Крестик закрывает приложение полностью: процессов и значка в трее не остаётся.\r\n\r\n"
            L"Если напоминания нужны при закрытом окне, включите «Закрывать окно в трей» в настройках: "
            L"тогда окно прячется, вернуть его можно двойным щелчком по значку, а завершить — командой «Выход».",
        };

        auto band = gcnew Panel();
        band->Dock = DockStyle::Top;
        band->Height = 76;
        band->BackColor = Color::FromArgb(47, 59, 143);

        auto caption = gcnew Label();
        caption->Text = L"Обучение";
        caption->ForeColor = Color::White;
        caption->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
        caption->AutoSize = true;
        caption->Location = Drawing::Point(24, 10);
        band->Controls->Add(caption);

        counter = gcnew Label();
        counter->ForeColor = Color::FromArgb(199, 204, 240);
        counter->AutoSize = true;
        counter->Location = Drawing::Point(26, 48);
        band->Controls->Add(counter);

        heading = gcnew Label();
        heading->AutoSize = false;
        heading->Location = Drawing::Point(22, 88);
        heading->Size = Drawing::Size(476, 34);
        heading->Font = gcnew Drawing::Font(L"Segoe UI", 14, FontStyle::Bold);
        heading->ForeColor = Color::FromArgb(45, 37, 100);

        bodyText = gcnew Label();
        bodyText->AutoSize = false;
        bodyText->Location = Drawing::Point(24, 126);
        bodyText->Size = Drawing::Size(472, 186);
        bodyText->Font = gcnew Drawing::Font(L"Segoe UI", 10);
        bodyText->ForeColor = Color::FromArgb(75, 85, 99);

        auto hint = gcnew Label();
        hint->AutoSize = false;
        hint->Location = Drawing::Point(24, 314);
        hint->Size = Drawing::Size(472, 34);
        hint->Font = gcnew Drawing::Font(L"Segoe UI", 8.5f, FontStyle::Italic);
        hint->ForeColor = Color::FromArgb(120, 130, 145);
        hint->Text = L"Окно не блокирует приложение: выполните шаг в главном окне и вернитесь за следующим.";

        auto buttons = gcnew FlowLayoutPanel();
        buttons->Dock = DockStyle::Bottom;
        buttons->FlowDirection = FlowDirection::RightToLeft;
        buttons->Height = 56;
        buttons->Padding = System::Windows::Forms::Padding(0, 10, 20, 10);

        nextButton = gcnew Button();
        nextButton->Width = 130;
        nextButton->Height = 34;
        nextButton->Text = L"Далее";
        nextButton->BackColor = Color::FromArgb(79, 70, 229);
        nextButton->ForeColor = Color::White;
        nextButton->FlatStyle = FlatStyle::Flat;
        nextButton->FlatAppearance->BorderSize = 0;
        nextButton->Click += gcnew EventHandler(this, &TutorialForm::OnNext);

        backButton = gcnew Button();
        backButton->Width = 110;
        backButton->Height = 34;
        backButton->Text = L"Назад";
        backButton->Click += gcnew EventHandler(this, &TutorialForm::OnBack);

        auto closeButton = gcnew Button();
        closeButton->Width = 110;
        closeButton->Height = 34;
        closeButton->Text = L"Закрыть";
        closeButton->Click += gcnew EventHandler(this, &TutorialForm::OnClose);

        buttons->Controls->Add(nextButton);
        buttons->Controls->Add(backButton);
        buttons->Controls->Add(closeButton);

        Controls->Add(band);
        Controls->Add(heading);
        Controls->Add(bodyText);
        Controls->Add(hint);
        Controls->Add(buttons);

        ShowStep(0);
    }

private:
    void ShowStep(int index) {
        if (index < 0) index = 0;
        if (index >= titles->Length) index = titles->Length - 1;
        current = index;
        heading->Text = titles[index];
        bodyText->Text = texts[index];
        counter->Text = String::Format(L"Шаг {0} из {1}", index + 1, titles->Length);
        backButton->Enabled = index > 0;
        nextButton->Text = index == titles->Length - 1 ? L"Готово" : L"Далее";
        Action<int>^ handler = StepChanged;
        if (handler != nullptr) handler(index);
    }

    void OnNext(Object^, EventArgs^) {
        if (current == titles->Length - 1) {
            Close();
            return;
        }
        ShowStep(current + 1);
    }

    void OnBack(Object^, EventArgs^) {
        ShowStep(current - 1);
    }

    void OnClose(Object^, EventArgs^) {
        Close();
    }
};

// Короткий вопрос при первом запуске: проходить обучение или пропустить.
public ref class WelcomeForm sealed : Form {
public:
    WelcomeForm() {
        Text = L"Добро пожаловать";
        StartPosition = FormStartPosition::CenterParent;
        ClientSize = Drawing::Size(560, 260);
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        ShowInTaskbar = false;
        BackColor = Color::FromArgb(243, 244, 250);
        Font = gcnew Drawing::Font(L"Segoe UI", 10);

        auto band = gcnew Panel();
        band->Dock = DockStyle::Top;
        band->Height = 64;
        band->BackColor = Color::FromArgb(47, 59, 143);

        auto caption = gcnew Label();
        caption->Text = L"Трекер привычек";
        caption->ForeColor = Color::White;
        caption->Font = gcnew Drawing::Font(L"Segoe UI", 16, FontStyle::Bold);
        caption->AutoSize = true;
        caption->Location = Drawing::Point(22, 14);
        band->Controls->Add(caption);

        auto text = gcnew Label();
        text->AutoSize = false;
        text->Location = Drawing::Point(24, 86);
        text->Size = Drawing::Size(512, 100);
        text->Font = gcnew Drawing::Font(L"Segoe UI", 10.5f);
        text->ForeColor = Color::FromArgb(75, 85, 99);
        text->Text = L"Похоже, вы здесь впервые.\r\n\r\n"
                     L"Хотите пройти короткое обучение? Четыре шага по 10–15 секунд: как отмечать привычки, "
                     L"где смотреть прогресс и как работают напоминания.";

        auto buttons = gcnew FlowLayoutPanel();
        buttons->Dock = DockStyle::Bottom;
        buttons->FlowDirection = FlowDirection::RightToLeft;
        buttons->Height = 60;
        buttons->Padding = System::Windows::Forms::Padding(0, 10, 20, 10);

        auto start = gcnew Button();
        start->Text = L"Пройти обучение";
        start->Width = 160;
        start->Height = 34;
        start->BackColor = Color::FromArgb(79, 70, 229);
        start->ForeColor = Color::White;
        start->FlatStyle = FlatStyle::Flat;
        start->FlatAppearance->BorderSize = 0;
        start->DialogResult = System::Windows::Forms::DialogResult::Yes;

        auto skip = gcnew Button();
        skip->Text = L"Пропустить";
        skip->Width = 120;
        skip->Height = 34;
        skip->DialogResult = System::Windows::Forms::DialogResult::No;

        buttons->Controls->Add(start);
        buttons->Controls->Add(skip);

        Controls->Add(band);
        Controls->Add(text);
        Controls->Add(buttons);

        AcceptButton = start;
        CancelButton = skip;
    }
};

} // namespace HabitTrackerApp




