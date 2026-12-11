#pragma once

#include "HabitEditForm.h"
#include "HabitDetailsForm.h"
#include "ApplicationServices.h"
#include "HistoryChart.h"
#include "Theme.h"
#include "DarkDateField.h"
#include "ThemeToggle.h"
#include "TutorialForm.h"
#include "../HabitTracker.Data/HabitRepository.h"
#include "../HabitTracker.Domain/Date.h"
#include "../HabitTracker.Domain/Schedule.h"
#include "../HabitTracker.Domain/Statistics.h"

#include <vcclr.h>
#include <string>
#include <vector>

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace HabitTrackerApp {

public ref class MainForm sealed : Form {
private:
    habit::ApplicationServices* services_;
    ListView^ todayList;
    ListView^ allList;
    ListView^ statsList;
    Label^ todayEmpty;
    Label^ allEmpty;
    Label^ statsEmpty;
    ListView^ historyList;
    HistoryChart^ historyChart;
    Panel^ historyHost;
    TableLayoutPanel^ statsBody;
    ComboBox^ statsPeriodBox;
    bool refreshingStats = false;
    Label^ todayCount;
    Drawing::Font^ boldRowFont;
    TutorialForm^ tutorialWindow;
    Label^ helpButton;
    ToolTip^ helpTip;
    CheckBox^ trayBox;
    ThemeToggle^ themeToggle;
    CheckBox^ systemThemeBox;
    TabControl^ tabs;
    Panel^ tabHost;
    FlowLayoutPanel^ tabBarPanel;
    array<Button^>^ tabButtons;
    int dragFromIndex = -1;
    bool hasPendingUndo = false;
    DateTime undoDeadline = DateTime::MinValue;
    Label^ dayTitle;
    DarkDateField^ dayPicker;
    ComboBox^ timezoneBox;
    ComboBox^ pastDaysBox;
    CheckBox^ autostartBox;
    System::Collections::Generic::List<TimeZoneInfo^>^ zoneChoices;
    bool updatingDayPicker = false;
    Button^ deleteButton;
    Button^ undoButton;
    System::Windows::Forms::Timer^ deleteTimer;

public:
    explicit MainForm(habit::HabitRepository* repository)
        : services_(new habit::ApplicationServices(*repository)) {
        String^ themeSetting = Managed(services_->getSetting(L"theme", L"system"));
        Theme::Dark = themeSetting == L"dark" || (themeSetting == L"system" && Theme::SystemPrefersDark());
        auto settings = services_->getSettings();
        if (settings.timeZoneId.empty()) {
            settings.timeZoneId = Native(TimeZoneInfo::Local->Id);
            services_->saveSettings(settings);
        }
        Text = L"Трекер привычек";
        StartPosition = FormStartPosition::CenterScreen;
        MinimumSize = Drawing::Size(800, 600);
        Size = Drawing::Size(1000, 700);
        AutoScaleMode = System::Windows::Forms::AutoScaleMode::Dpi;
        Font = gcnew Drawing::Font(L"Segoe UI", 10);
        BackColor = Color::FromArgb(243, 244, 250);
        // Иконка окна берётся из ресурса самого EXE, чтобы совпадала с иконкой файла.
        try {
            auto exeIcon = Drawing::Icon::ExtractAssociatedIcon(Application::ExecutablePath);
            if (exeIcon != nullptr) Icon = exeIcon;
        } catch (Exception^) {
        }

        auto outer = gcnew TableLayoutPanel();
        outer->Dock = DockStyle::Fill;
        outer->RowCount = 2;
        outer->ColumnCount = 1;
        outer->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 92));
        outer->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        Controls->Add(outer);

        auto heading = gcnew Panel();
        heading->Dock = DockStyle::Fill;
        heading->BackColor = Color::FromArgb(45, 37, 100);
        auto title = gcnew Label();
        title->Text = L"Трекер привычек";
        title->Font = gcnew Drawing::Font(L"Segoe UI", 18, FontStyle::Bold);
        title->ForeColor = Color::White;
        title->AutoSize = true;
        title->Location = Point(24, 16);
        heading->Controls->Add(title);
        auto subtitle = gcnew Label();
        subtitle->Text = L"Планируйте и отмечайте важное каждый день";
        subtitle->Font = gcnew Drawing::Font(L"Segoe UI", 10);
        subtitle->ForeColor = Color::FromArgb(210, 204, 245);
        subtitle->AutoSize = true;
        subtitle->Location = Point(26, 53);
        heading->Controls->Add(subtitle);

        // Тихая кнопка «?» в правом углу шапки — вызывает обучение.
        helpButton = gcnew Label();
        helpButton->Text = L"?";
        helpButton->Size = Drawing::Size(34, 34);
        helpButton->AutoSize = false;
        helpButton->BackColor = Color::FromArgb(58, 49, 120);
        helpButton->ForeColor = Color::FromArgb(152, 145, 205);
        helpButton->Font = gcnew Drawing::Font(L"Segoe UI", 14, FontStyle::Bold);
        helpButton->Cursor = Cursors::Hand;
        helpButton->TextAlign = ContentAlignment::MiddleCenter;
        helpButton->Click += gcnew EventHandler(this, &MainForm::OnShowTutorial);
        helpButton->MouseEnter += gcnew EventHandler(this, &MainForm::OnHelpEnter);
        helpButton->MouseLeave += gcnew EventHandler(this, &MainForm::OnHelpLeave);
        auto circle = gcnew System::Drawing::Drawing2D::GraphicsPath();
        circle->AddEllipse(0, 0, helpButton->Size.Width, helpButton->Size.Height);
        helpButton->Region = gcnew System::Drawing::Region(circle);
        heading->Controls->Add(helpButton);
        heading->Resize += gcnew EventHandler(this, &MainForm::OnHeaderResize);
        helpTip = gcnew ToolTip();
        helpTip->SetToolTip(helpButton, L"Обучение");

        outer->Controls->Add(heading, 0, 0);

        // Своя полоса вкладок: системный TabControl в тёмной теме оставляет светлую полосу справа.
        outer->RowCount = 3;
        outer->RowStyles->Insert(1, gcnew RowStyle(SizeType::Absolute, 46));
        tabBarPanel = gcnew FlowLayoutPanel();
        auto tabBar = tabBarPanel;
        tabBar->Dock = DockStyle::Fill;
        tabBar->BackColor = Theme::Dark ? Theme::Page() : Color::FromArgb(240, 240, 240);
        tabBar->Padding = System::Windows::Forms::Padding(8, 6, 8, 0);
        tabBar->WrapContents = false;
        outer->Controls->Add(tabBar, 0, 1);

        tabs = gcnew TabControl();
        tabs->Font = gcnew Drawing::Font(L"Segoe UI", 10);
        tabs->SizeMode = TabSizeMode::Fixed;
        tabs->ItemSize = Drawing::Size(150, 42);
        BuildTodayPage(tabs);
        BuildAllPage(tabs);
        BuildStatsPage(tabs);
        BuildSettingsPage(tabs);

        tabHost = gcnew Panel();
        tabHost->Dock = DockStyle::Fill;
        tabHost->BackColor = Theme::Dark ? Theme::Page() : Color::FromArgb(243, 244, 250);
        tabs->Dock = DockStyle::None;
        tabs->Location = Drawing::Point(0, -46);
        tabs->Size = Drawing::Size(800, 600);
        tabs->Anchor = AnchorStyles::Top | AnchorStyles::Left | AnchorStyles::Right | AnchorStyles::Bottom;
        tabHost->Controls->Add(tabs);
        outer->Controls->Add(tabHost, 0, 2);

        array<String^>^ tabTitles = {L"Сегодня", L"Все привычки", L"Статистика", L"Настройки"};
        tabButtons = gcnew array<Button^>(tabTitles->Length);
        for (int index = 0; index < tabTitles->Length; ++index) {
            auto tabButton = gcnew Button();
            tabButton->Text = tabTitles[index];
            tabButton->Width = 150;
            tabButton->Height = 34;
            tabButton->Font = gcnew Drawing::Font(L"Segoe UI", 10);
            tabButton->FlatStyle = FlatStyle::Flat;
            tabButton->UseVisualStyleBackColor = false;
            tabButton->FlatAppearance->BorderSize = 1;
            tabButton->FlatAppearance->BorderColor = Theme::Dark ? Theme::HeaderAccent() : Color::FromArgb(214, 216, 232);
            tabButton->Cursor = Cursors::Hand;
            tabButton->Margin = System::Windows::Forms::Padding(0, 0, 6, 0);
            tabButton->Tag = index;
            tabButton->Click += gcnew EventHandler(this, &MainForm::OnTabButtonClick);
            tabBar->Controls->Add(tabButton);
            tabButtons[index] = tabButton;
        }
        tabs->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnTabChanged);
        tabHost->Resize += gcnew EventHandler(this, &MainForm::OnTabHostResize);
        SelectTab(0);

        todayList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        allList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        statsList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        if (historyList != nullptr) historyList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        StyleControls(this);

        deleteTimer = gcnew System::Windows::Forms::Timer();
        deleteTimer->Interval = 500;
        deleteTimer->Tick += gcnew EventHandler(this, &MainForm::OnDeleteTimer);
        Shown += gcnew EventHandler(this, &MainForm::OnFirstShown);
        Resize += gcnew EventHandler(this, &MainForm::OnFormResize);
        Theme::Apply(this);
        RefreshData();
    }

    // Колонки списков подстраиваются под ширину окна, чтобы не появлялась горизонтальная прокрутка.
    void AdjustColumns(ListView^ list, array<int>^ weights) {
        if (list == nullptr || list->Columns->Count == 0 || weights == nullptr) return;
        const int available = list->ClientSize.Width - 8;
        if (available < 200) return;
        int total = 0;
        for each (int weight in weights) total += weight;
        if (total <= 0) return;
        int used = 0;
        for (int index = 0; index < list->Columns->Count && index < weights->Length; ++index) {
            int width = index == weights->Length - 1
                ? Math::Max(70, available - used)
                : Math::Max(70, static_cast<int>(available * (static_cast<double>(weights[index]) / total)));
            list->Columns[index]->Width = width;
            used += width;
        }
    }

    void AdjustAllColumns() {
        AdjustColumns(todayList, gcnew array<int>{240, 120, 200, 90, 140});
        AdjustColumns(allList, gcnew array<int>{250, 220, 130, 120});
        AdjustColumns(statsList, gcnew array<int>{145, 105, 105, 185, 185});
        AdjustColumns(historyList, gcnew array<int>{120, 100, 300});
    }

    // Список привычек и таблица истории делят высоту пропорционально, но не меньше 90 пикселей каждый.
    // График на маленьких окнах сжимается, чтобы обе таблицы оставались целиком в кадре.
    void AdjustStatsRows() {
        if (statsBody == nullptr) return;
        const int bodyHeight = statsBody->ClientSize.Height;
        if (bodyHeight < 200) return;
        const int chartHeight = bodyHeight >= 520 ? 102 : Math::Max(64, bodyHeight / 6);
        int available = bodyHeight - 26 - chartHeight - 16;
        if (available < 180) available = 180;
        const int statsHeight = Math::Max(90, static_cast<int>(available * 0.40));
        const int historyHeight = Math::Max(90, available - statsHeight);
        statsBody->RowStyles[2] = gcnew RowStyle(SizeType::Absolute, chartHeight);
        statsBody->RowStyles[0] = gcnew RowStyle(SizeType::Absolute, statsHeight);
        statsBody->RowStyles[3] = gcnew RowStyle(SizeType::Absolute, historyHeight);
        if (historyChart != nullptr) {
            const int chartControlHeight = Math::Max(48, chartHeight - 10);
            if (historyChart->Height != chartControlHeight) historyChart->Height = chartControlHeight;
        }
    }

    void OnStatsBodyResized(Object^, EventArgs^) {
        AdjustStatsRows();
    }

    void OnListResized(Object^ sender, EventArgs^) {
        if (sender == todayList) AdjustColumns(todayList, gcnew array<int>{240, 120, 200, 90, 140});
        else if (sender == allList) AdjustColumns(allList, gcnew array<int>{250, 220, 130, 120});
        else if (sender == statsList) AdjustColumns(statsList, gcnew array<int>{145, 105, 105, 185, 185});
        else if (sender == historyList) AdjustColumns(historyList, gcnew array<int>{120, 100, 300});
    }

    void OnFormResize(Object^, EventArgs^) {
        AdjustAllColumns();
        OnHeaderResize(nullptr, EventArgs::Empty);
    }

    // Переключение темы без перезапуска: страницы пересоздаются, чтобы фон и контролы получили новые цвета.
    void ApplyThemeNow(bool dark) {
        Theme::Dark = dark;
        RebuildPages();
        if (tabBarPanel != nullptr) tabBarPanel->BackColor = dark ? Theme::Page() : Color::FromArgb(240, 240, 240);
        if (tabHost != nullptr) tabHost->BackColor = dark ? Theme::Page() : Color::FromArgb(243, 244, 250);
        if (tabs != nullptr) tabs->BackColor = dark ? Theme::Page() : Color::White;
        if (themeToggle != nullptr) themeToggle->Invalidate();
        if (dayPicker != nullptr) dayPicker->RefreshTheme();
        UpdateTabStyles(tabs == nullptr ? 0 : tabs->SelectedIndex);
        RefreshData();
        Invalidate(true);
    }

    // Пересоздание вкладок: старые страницы убираем, новые строим уже под текущую тему.
    void RebuildPages() {
        if (tabs == nullptr) return;
        const int selected = tabs->SelectedIndex;
        for each (TabPage ^ page in tabs->TabPages) delete page;
        tabs->TabPages->Clear();
        BuildTodayPage(tabs);
        BuildAllPage(tabs);
        BuildStatsPage(tabs);
        BuildSettingsPage(tabs);
        todayList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        allList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        statsList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        if (historyList != nullptr) historyList->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnListResized);
        Theme::Apply(this);
        AdjustAllColumns();
        AdjustStatsRows();
        SelectTab(Math::Max(0, selected));
    }

    void OnLayoutSettled(Object^ sender, EventArgs^) {
        auto timer = safe_cast<System::Windows::Forms::Timer^>(sender);
        timer->Stop();
        delete timer;
        AdjustAllColumns();
        AdjustStatsRows();
    }

    void RefreshVisibleData() {
        SyncDayPicker();
        RefreshData();
    }

    // Крестик закрывает приложение полностью, если пользователь не включил «Закрывать окно в трей».
    bool CloseToTrayEnabled() {
        try {
            return services_->getSetting(L"close_to_tray", L"0") == L"1";
        } catch (const std::exception&) {
            return false;
        }
    }

    ~MainForm() {
        if (deleteTimer != nullptr) {
            deleteTimer->Stop();
            delete deleteTimer;
        }
        delete services_;
        services_ = nullptr;
    }

private:
    static std::wstring Native(String^ text) {
        pin_ptr<const wchar_t> chars = PtrToStringChars(text);
        return std::wstring(chars);
    }

    static String^ Managed(const std::wstring& text) {
        return gcnew String(text.c_str());
    }

    static ListView^ MakeList() {
        auto list = gcnew ListView();
        list->Dock = DockStyle::Fill;
        list->View = System::Windows::Forms::View::Details;
        list->FullRowSelect = true;
        list->HideSelection = false;
        list->GridLines = false;
        list->BorderStyle = BorderStyle::None;
        list->BackColor = Color::White;
        list->Font = gcnew Drawing::Font(L"Segoe UI", 10);
        // Пустая картинка задаёт минимальную высоту строки, чтобы текст не липнул к краям.
        auto rowHeight = gcnew ImageList();
        rowHeight->ImageSize = Drawing::Size(1, 22);
        list->SmallImageList = rowHeight;
        return list;
    }

    static Label^ MakeEmptyMessage(String^ text) {
        auto label = gcnew Label();
        label->Text = text;
        label->Dock = DockStyle::Fill;
        label->TextAlign = ContentAlignment::MiddleCenter;
        label->BackColor = Color::White;
        label->ForeColor = Color::FromArgb(112, 115, 140);
        label->Font = gcnew Drawing::Font(L"Segoe UI", 11);
        return label;
    }

    static void StyleControls(Control^ root) {
        for each (Control ^ control in root->Controls) {
            if (auto button = dynamic_cast<Button^>(control)) {
                button->FlatStyle = FlatStyle::Flat;
                button->FlatAppearance->BorderSize = 1;
                button->FlatAppearance->BorderColor = Color::FromArgb(214, 216, 232);
                button->BackColor = Color::White;
                button->ForeColor = Color::FromArgb(52, 48, 93);
                button->Cursor = Cursors::Hand;
                if (button->Text->Contains(L"Добавить") || button->Text == L"Отметить" ||
                    button->Text == L"Сохранить настройки") {
                    button->BackColor = Color::FromArgb(79, 70, 229);
                    button->ForeColor = Color::White;
                    button->FlatAppearance->BorderSize = 0;
                } else if (button->Text == L"Удалить") {
                    button->ForeColor = Color::FromArgb(185, 28, 48);
                }
            }
            StyleControls(control);
        }
    }

    void OnDrawTab(Object^ sender, DrawItemEventArgs^ args) {
        auto tabs = safe_cast<TabControl^>(sender);
        auto rect = tabs->GetTabRect(args->Index);
        const bool selected = args->Index == tabs->SelectedIndex;
        auto back = selected ? Theme::Surface() : Theme::Map(Color::FromArgb(233, 232, 247));
        auto ink = selected ? Theme::AccentInk() : Theme::Muted();
        auto brush = gcnew SolidBrush(back);
        args->Graphics->FillRectangle(brush, rect);
        delete brush;
        auto textBrush = gcnew SolidBrush(ink);
        auto textFont = gcnew Drawing::Font(L"Segoe UI", 10,
            selected ? FontStyle::Bold : FontStyle::Regular);
        auto format = gcnew StringFormat();
        format->Alignment = StringAlignment::Center;
        format->LineAlignment = StringAlignment::Center;
        args->Graphics->DrawString(tabs->TabPages[args->Index]->Text, textFont,
            textBrush, Drawing::RectangleF(static_cast<float>(rect.X),
                static_cast<float>(rect.Y), static_cast<float>(rect.Width),
                static_cast<float>(rect.Height)), format);
        delete textBrush;
        delete textFont;
        delete format;
    }

    static TableLayoutPanel^ PageLayout(TabPage^ page) {
        auto panel = gcnew TableLayoutPanel();
        panel->Dock = DockStyle::Fill;
        panel->Padding = System::Windows::Forms::Padding(18);
        panel->ColumnCount = 1;
        panel->RowCount = 3;
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 48));
        panel->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
        panel->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        page->Controls->Add(panel);
        return panel;
    }

    static Label^ PageTitle(String^ text) {
        auto label = gcnew Label();
        label->Text = text;
        label->Dock = DockStyle::Fill;
        label->Font = gcnew Drawing::Font(L"Segoe UI", 16, FontStyle::Bold);
        label->ForeColor = Color::FromArgb(31, 41, 55);
        return label;
    }

    void BuildTodayPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Сегодня");
        page->BackColor = Color::FromArgb(243, 244, 250);
        auto layout = PageLayout(page);
        dayTitle = PageTitle(L"Запланировано сегодня");
        layout->Controls->Add(dayTitle, 0, 0);
        todayCount = gcnew Label();
        todayCount->AutoSize = true;
        todayCount->Text = L"Загрузка...";
        todayCount->ForeColor = Color::FromArgb(90, 100, 115);
        todayCount->Margin = System::Windows::Forms::Padding(0, 6, 20, 0);
        todayCount->Font = gcnew Drawing::Font(L"Segoe UI", 11, FontStyle::Bold);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        actions->AutoSize = true;
        actions->WrapContents = true;
        actions->Controls->Add(todayCount);
        auto dateLabel = gcnew Label();
        dateLabel->Text = L"Дата:";
        dateLabel->AutoSize = true;
        dateLabel->Margin = System::Windows::Forms::Padding(0, 9, 3, 0);
        actions->Controls->Add(dateLabel);
        dayPicker = gcnew DarkDateField();
        dayPicker->Width = 125;
        dayPicker->Height = 26;
        auto localToday = CurrentLocalDate();
        dayPicker->Value = localToday;
        dayPicker->MinDate = localToday.AddDays(-services_->getSettings().pastEditDays);
        dayPicker->MaxDate = localToday;
        dayPicker->Enabled = services_->getSettings().pastEditDays > 0;
        dayPicker->ValueChanged += gcnew EventHandler(this, &MainForm::OnDateChanged);
        actions->Controls->Add(dayPicker);
        auto mark = gcnew Button();
        mark->Text = L"Отметить";
        mark->Width = 115;
        mark->Height = 32;
        mark->Click += gcnew EventHandler(this, &MainForm::OnMark);
        actions->Controls->Add(mark);
        auto unmark = gcnew Button();
        unmark->Text = L"Снять отметку";
        unmark->Width = 140;
        unmark->Height = 32;
        unmark->Click += gcnew EventHandler(this, &MainForm::OnUnmark);
        actions->Controls->Add(unmark);
        auto create = gcnew Button();
        create->Text = L"+ Добавить привычку";
        create->Width = 180;
        create->Height = 32;
        create->Click += gcnew EventHandler(this, &MainForm::OnAdd);
        actions->Controls->Add(create);
        auto hint = gcnew Label();
        hint->Text = L"двойной щелчок по строке — отметить или снять";
        hint->AutoSize = true;
        hint->ForeColor = Color::FromArgb(120, 130, 145);
        hint->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Italic);
        hint->Margin = System::Windows::Forms::Padding(6, 11, 0, 0);
        actions->Controls->Add(hint);
        layout->Controls->Add(actions, 0, 1);
        todayList = MakeList();
        todayList->Columns->Add(L"Привычка", 240);
        todayList->Columns->Add(L"Выполнение", 120);
        todayList->Columns->Add(L"Расписание", 200);
        todayList->Columns->Add(L"Серия", 90);
        todayList->Columns->Add(L"Неделя", 140);
        todayList->DoubleClick += gcnew EventHandler(this, &MainForm::OnTodayDoubleClick);
        todayList->KeyDown += gcnew KeyEventHandler(this, &MainForm::OnTodayKeyDown);
        auto listHost = gcnew Panel();
        listHost->Dock = DockStyle::Fill;
        listHost->Controls->Add(todayList);
        todayEmpty = MakeEmptyMessage(L"На эту дату нет запланированных привычек.\r\nДобавьте первую привычку.");
        listHost->Controls->Add(todayEmpty);
        todayEmpty->BringToFront();
        layout->Controls->Add(listHost, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildAllPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Все привычки");
        page->BackColor = Color::FromArgb(243, 244, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Все привычки"), 0, 0);
        auto actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        actions->AutoSize = true;
        actions->WrapContents = true;
        auto add = gcnew Button();
        add->Text = L"+ Добавить привычку";
        add->Width = 180;
        add->Height = 32;
        add->Click += gcnew EventHandler(this, &MainForm::OnAdd);
        actions->Controls->Add(add);
        auto details = gcnew Button();
        details->Text = L"Подробнее";
        details->Width = 110;
        details->Height = 32;
        details->Click += gcnew EventHandler(this, &MainForm::OnDetails);
        actions->Controls->Add(details);
        auto edit = gcnew Button();
        edit->Text = L"Изменить";
        edit->Width = 110;
        edit->Height = 32;
        edit->Click += gcnew EventHandler(this, &MainForm::OnEdit);
        actions->Controls->Add(edit);
        auto toggle = gcnew Button();
        toggle->Text = L"Включить / отключить";
        toggle->Width = 170;
        toggle->Height = 32;
        toggle->Click += gcnew EventHandler(this, &MainForm::OnToggle);
        actions->Controls->Add(toggle);
        deleteButton = gcnew Button();
        deleteButton->Text = L"Удалить";
        deleteButton->Width = 95;
        deleteButton->Height = 32;
        deleteButton->Click += gcnew EventHandler(this, &MainForm::OnDelete);
        actions->Controls->Add(deleteButton);
        undoButton = gcnew Button();
        undoButton->Text = L"Отменить удаление";
        undoButton->Width = 150;
        undoButton->Height = 32;
        undoButton->Enabled = false;
        undoButton->Click += gcnew EventHandler(this, &MainForm::OnUndoDelete);
        actions->Controls->Add(undoButton);
        auto moveUp = gcnew Button();
        moveUp->Text = L"Выше";
        moveUp->Width = 75;
        moveUp->Height = 32;
        moveUp->Click += gcnew EventHandler(this, &MainForm::OnMoveUp);
        actions->Controls->Add(moveUp);
        auto moveDown = gcnew Button();
        moveDown->Text = L"Ниже";
        moveDown->Width = 75;
        moveDown->Height = 32;
        moveDown->Click += gcnew EventHandler(this, &MainForm::OnMoveDown);
        actions->Controls->Add(moveDown);
        layout->Controls->Add(actions, 0, 1);
        allList = MakeList();
        allList->Columns->Add(L"Название", 250);
        allList->Columns->Add(L"Расписание", 220);
        allList->Columns->Add(L"Состояние", 130);
        allList->Columns->Add(L"Дата начала", 120);
        allList->DoubleClick += gcnew EventHandler(this, &MainForm::OnDetails);
        allList->MouseDown += gcnew MouseEventHandler(this, &MainForm::OnAllListMouseDown);
        allList->MouseUp += gcnew MouseEventHandler(this, &MainForm::OnAllListMouseUp);
        auto listHost = gcnew Panel();
        listHost->Dock = DockStyle::Fill;
        listHost->Controls->Add(allList);
        allEmpty = MakeEmptyMessage(L"Пока нет привычек.\r\nНачните с кнопки «Добавить привычку».");
        listHost->Controls->Add(allEmpty);
        allEmpty->BringToFront();
        layout->Controls->Add(listHost, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildStatsPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Статистика");
        page->BackColor = Color::FromArgb(243, 244, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Серии и результаты"), 0, 0);
        auto controls = gcnew FlowLayoutPanel();
        controls->Dock = DockStyle::Fill;
        controls->AutoSize = true;
        auto note = gcnew Label();
        note->Text = L"Неделя: 7 дней. Месяц: с 1-го числа.";
        note->AutoSize = true;
        note->Margin = System::Windows::Forms::Padding(0, 9, 18, 0);
        note->ForeColor = Color::FromArgb(90, 100, 115);
        controls->Controls->Add(note);
        statsPeriodBox = gcnew ComboBox();
        statsPeriodBox->DropDownStyle = ComboBoxStyle::DropDownList;
        statsPeriodBox->Items->AddRange(gcnew array<Object^>{L"График: неделя", L"График: месяц"});
        statsPeriodBox->SelectedIndex = 0;
        statsPeriodBox->Width = 160;
        statsPeriodBox->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnStatsPeriodChanged);
        controls->Controls->Add(statsPeriodBox);
        layout->Controls->Add(controls, 0, 1);
        auto body = gcnew TableLayoutPanel();
        body->Dock = DockStyle::Fill;
        body->ColumnCount = 1;
        body->RowCount = 4;
        statsBody = body;
        body->ClientSizeChanged += gcnew EventHandler(this, &MainForm::OnStatsBodyResized);
        // Список привычек и таблица истории делят высоту страницы, а не висят на фиксированных пикселях.
        body->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 38));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 26));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 102));
        body->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 62));
        statsList = MakeList();
        statsList->Columns->Add(L"Привычка", 145);
        statsList->Columns->Add(L"Текущая серия", 105);
        statsList->Columns->Add(L"Лучшая серия", 105);
        statsList->Columns->Add(L"Неделя", 185);
        statsList->Columns->Add(L"Месяц", 185);
        statsList->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnStatsSelectionChanged);
        auto statsHost = gcnew Panel();
        statsHost->Dock = DockStyle::Fill;
        statsHost->Controls->Add(statsList);
        statsEmpty = MakeEmptyMessage(L"Статистика появится после создания привычки.");
        statsHost->Controls->Add(statsEmpty);
        statsEmpty->BringToFront();
        body->Controls->Add(statsHost, 0, 0);
        auto legend = gcnew Label();
        legend->Text = L"✓ выполнено   × пропущено   ? ожидается сегодня   – не планировалось   ! вне расписания";
        legend->Dock = DockStyle::Fill;
        legend->ForeColor = Color::FromArgb(65, 75, 90);
        body->Controls->Add(legend, 0, 1);
        historyHost = gcnew Panel();
        historyHost->Dock = DockStyle::Fill;
        historyHost->AutoScroll = true;
        historyHost->BackColor = Color::White;
        historyChart = gcnew HistoryChart();
        historyHost->Controls->Add(historyChart);
        body->Controls->Add(historyHost, 0, 2);
        historyList = MakeList();
        historyList->Columns->Add(L"Дата", 120);
        historyList->Columns->Add(L"День", 100);
        historyList->Columns->Add(L"Состояние", 300);
        historyList->MinimumSize = Drawing::Size(0, 120);
        body->Controls->Add(historyList, 0, 3);
        layout->Controls->Add(body, 0, 2);
        tabs->TabPages->Add(page);
    }

    void BuildSettingsPage(TabControl^ tabs) {
        auto page = gcnew TabPage(L"Настройки");
        page->BackColor = Color::FromArgb(243, 244, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(L"Настройки"), 0, 0);
        auto note = gcnew Label();
        note->Text = L"Часовой пояс определяет текущую дату; сохранённые отметки остаются на своих датах.";
        note->Dock = DockStyle::Fill;
        note->AutoSize = true;
        note->Margin = System::Windows::Forms::Padding(0, 0, 0, 14);
        note->ForeColor = Color::FromArgb(90, 100, 115);
        layout->Controls->Add(note, 0, 1);
        auto fields = gcnew TableLayoutPanel();
        fields->Dock = DockStyle::Fill;
        fields->ColumnCount = 2;
        fields->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Absolute, 190));
        fields->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100));
        fields->RowCount = 5;
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 54));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 54));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 54));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 64));
        fields->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100));
        auto zoneLabel = gcnew Label();
        zoneLabel->Text = L"Часовой пояс Windows";
        zoneLabel->Dock = DockStyle::Fill;
        zoneLabel->TextAlign = ContentAlignment::MiddleLeft;
        fields->Controls->Add(zoneLabel, 0, 0);
        timezoneBox = gcnew ComboBox();
        timezoneBox->DropDownStyle = ComboBoxStyle::DropDownList;
        timezoneBox->Dock = DockStyle::Fill;
        timezoneBox->DropDownWidth = 640;
        zoneChoices = gcnew System::Collections::Generic::List<TimeZoneInfo^>();
        const auto settings = services_->getSettings();
        for each (TimeZoneInfo ^ zone in TimeZoneInfo::GetSystemTimeZones()) {
            const int index = timezoneBox->Items->Add(zone->DisplayName + L" (" + zone->Id + L")");
            zoneChoices->Add(zone);
            if (Native(zone->Id) == settings.timeZoneId) timezoneBox->SelectedIndex = index;
        }
        fields->Controls->Add(timezoneBox, 1, 0);
        auto pastLabel = gcnew Label();
        pastLabel->Text = L"Исправление прошлых дней";
        pastLabel->Dock = DockStyle::Fill;
        pastLabel->TextAlign = ContentAlignment::MiddleLeft;
        fields->Controls->Add(pastLabel, 0, 1);
        pastDaysBox = gcnew ComboBox();
        pastDaysBox->DropDownStyle = ComboBoxStyle::DropDownList;
        pastDaysBox->Items->AddRange(gcnew array<Object^>{L"Только сегодня", L"7 дней", L"30 дней"});
        pastDaysBox->SelectedIndex = settings.pastEditDays == 7 ? 1 :
            (settings.pastEditDays == 30 ? 2 : 0);
        pastDaysBox->Width = 180;
        fields->Controls->Add(pastDaysBox, 1, 1);
        autostartBox = gcnew CheckBox();
        autostartBox->Text = L"Запускать при входе в Windows";
        autostartBox->Checked = settings.startAtLogin;
        autostartBox->AutoSize = true;
        trayBox = gcnew CheckBox();
        trayBox->Text = L"Закрывать окно в трей";
        trayBox->Checked = services_->getSetting(L"close_to_tray", L"0") == L"1";
        trayBox->AutoSize = true;
        trayBox->Margin = System::Windows::Forms::Padding(28, 0, 0, 0);
        themeToggle = gcnew ThemeToggle();
        themeToggle->Checked = Theme::Dark;
        themeToggle->Margin = System::Windows::Forms::Padding(28, 4, 6, 0);
        auto themeCaption = gcnew Label();
        themeCaption->Text = L"Тёмная тема";
        themeCaption->AutoSize = true;
        themeCaption->Margin = System::Windows::Forms::Padding(0, 6, 0, 0);
        systemThemeBox = gcnew CheckBox();
        systemThemeBox->Text = L"Как в системе";
        systemThemeBox->Checked = services_->getSetting(L"theme", L"system") == L"system";
        systemThemeBox->AutoSize = true;
        systemThemeBox->Margin = System::Windows::Forms::Padding(14, 4, 0, 0);
        auto behaviorRow = gcnew FlowLayoutPanel();
        behaviorRow->Dock = DockStyle::Fill;
        behaviorRow->Controls->Add(autostartBox);
        behaviorRow->Controls->Add(trayBox);
        behaviorRow->Controls->Add(themeToggle);
        behaviorRow->Controls->Add(themeCaption);
        behaviorRow->Controls->Add(systemThemeBox);
        fields->Controls->Add(behaviorRow, 1, 2);
        auto save = gcnew Button();
        save->Text = L"Сохранить настройки";
        save->Width = 190;
        save->Height = 34;
        save->Click += gcnew EventHandler(this, &MainForm::OnSaveSettings);
        auto settingsRow = gcnew FlowLayoutPanel();
        settingsRow->Dock = DockStyle::Fill;
        settingsRow->FlowDirection = FlowDirection::LeftToRight;
        settingsRow->Controls->Add(save);
        auto tutorial = gcnew Button();
        tutorial->Text = L"Пройти обучение";
        tutorial->Width = 160;
        tutorial->Height = 34;
        tutorial->Margin = System::Windows::Forms::Padding(10, 3, 0, 0);
        tutorial->Click += gcnew EventHandler(this, &MainForm::OnShowTutorial);
        settingsRow->Controls->Add(tutorial);
        fields->Controls->Add(settingsRow, 1, 3);
        auto privacy = gcnew Label();
        privacy->Text = L"База: %LOCALAPPDATA%\\HabitTracker\\habits.db, без шифрования. " + Environment::NewLine +
                        L"Крестик завершает приложение, работа в трее — переключателем выше.";
        privacy->Dock = DockStyle::Fill;
        privacy->AutoSize = false;
        fields->Controls->Add(privacy, 0, 4);
        fields->SetColumnSpan(privacy, 2);
        layout->Controls->Add(fields, 0, 2);
        tabs->TabPages->Add(page);
    }

    static void AddPlaceholderPage(TabControl^ tabs, String^ name, String^ detail) {
        auto page = gcnew TabPage(name);
        page->BackColor = Color::FromArgb(247, 248, 250);
        auto layout = PageLayout(page);
        layout->Controls->Add(PageTitle(name), 0, 0);
        auto note = gcnew Label();
        note->Text = detail;
        note->Dock = DockStyle::Fill;
        note->ForeColor = Color::FromArgb(90, 100, 115);
        layout->Controls->Add(note, 0, 1);
        tabs->TabPages->Add(page);
    }

    static String^ ScheduleText(const habit::Schedule& schedule) {
        if (schedule.frequency == habit::Frequency::Daily) return L"Каждый день";
        if (schedule.frequency == habit::Frequency::Interval) return String::Format(L"Каждые {0} дн.", schedule.intervalDays);
        array<String^>^ names = {L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб", L"Вс"};
        auto selected = gcnew System::Collections::Generic::List<String^>();
        for (int i = 0; i < 7; ++i) if ((schedule.weekdaysMask & (1 << i)) != 0) selected->Add(names[i]);
        return String::Join(L", ", selected->ToArray());
    }

    static String^ SummaryText(const habit::PeriodStats& stats) {
        if (stats.due == 0) return L"Нет запланированных дней";
        const int percent = static_cast<int>(100.0 * stats.completed / stats.due + 0.5);
        return String::Format(L"{0}/{1} ({2}%), пропусков: {3}",
            stats.completed, stats.due, percent, stats.missed);
    }

    // Короткая сводка за неделю для списка «Сегодня»: «3/5 (60%)».
    static String^ WeekText(const habit::PeriodStats& stats) {
        if (stats.due == 0) return L"нет ожидаемых";
        const int percent = static_cast<int>(100.0 * stats.completed / stats.due + 0.5);
        return String::Format(L"{0}/{1} ({2}%)", stats.completed, stats.due, percent);
    }

    static std::wstring UtcText(DateTime value) {
        return Native(value.ToUniversalTime().ToString(L"yyyy-MM-ddTHH:mm:ss.fffZ",
            System::Globalization::CultureInfo::InvariantCulture));
    }

    DateTime CurrentLocalDate() {
        const auto settings = services_->getSettings();
        TimeZoneInfo^ zone = TimeZoneInfo::Local;
        try {
            if (!settings.timeZoneId.empty()) {
                zone = TimeZoneInfo::FindSystemTimeZoneById(Managed(settings.timeZoneId));
            }
        } catch (TimeZoneNotFoundException^) {
            zone = TimeZoneInfo::Local;
        } catch (InvalidTimeZoneException^) {
            zone = TimeZoneInfo::Local;
        }
        return TimeZoneInfo::ConvertTimeFromUtc(DateTime::UtcNow, zone).Date;
    }

    void OnStatsPeriodChanged(Object^, EventArgs^) { UpdateHistory(); }
    void OnStatsSelectionChanged(Object^, EventArgs^) {
        if (!refreshingStats) UpdateHistory();
    }

    void UpdateHistory() {
        if (historyList == nullptr || historyChart == nullptr) return;
        historyList->Items->Clear();
        if (statsList->SelectedItems->Count == 0) {
            historyChart->SetData(gcnew array<int>(0), gcnew array<int>(0));
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(statsList->SelectedItems[0]->Tag));
            auto today = CurrentLocalDate();
            const auto todayDay = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            const auto monthStart = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), 1});
            const auto first = statsPeriodBox->SelectedIndex == 1 ? monthStart : todayDay - 6;
            array<String^>^ weekdayNames = {L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб", L"Вс"};
            for (const auto& record : services_->listAll()) {
                if (record.id != id) continue;
                const auto completions = services_->listCompletions(id);
                const int count = todayDay - first + 1;
                auto days = gcnew array<int>(count);
                auto states = gcnew array<int>(count);
                for (int i = 0; i < count; ++i) {
                    const auto date = first + i;
                    const bool due = services_->isDue(record.schedule, date);
                    const bool done = completions.count(date) != 0;
                    const int stateCode = !due ? (done ? 4 : 0) :
                        (done ? 1 : (date == todayDay ? 3 : 2));
                    const auto civil = habit::fromDayNumber(date);
                    days[i] = static_cast<int>(civil.day);
                    states[i] = stateCode;
                    auto row = gcnew ListViewItem(String::Format(L"{0:D2}.{1:D2}.{2:D4}",
                        civil.day, civil.month, civil.year));
                    row->SubItems->Add(weekdayNames[habit::isoWeekday(date) - 1]);
                    row->SubItems->Add(stateCode == 0 ? L"Не планировалось" :
                        stateCode == 1 ? L"Выполнено" :
                        stateCode == 2 ? L"Пропущено" :
                        stateCode == 3 ? L"Ожидается сегодня" : L"Вне текущего расписания");
                    historyList->Items->Insert(0, row);
                }
                historyChart->SetData(days, states);
                return;
            }
        } catch (const std::exception&) {
            historyList->Items->Clear();
            historyChart->SetData(gcnew array<int>(0), gcnew array<int>(0));
        }
    }

    void SyncDayPicker() {
        updatingDayPicker = true;
        auto today = CurrentLocalDate();
        dayPicker->MinDate = DateTime(1753, 1, 1);
        dayPicker->MaxDate = DateTime(9998, 12, 31);
        dayPicker->Value = today;
        dayPicker->MinDate = today.AddDays(-services_->getSettings().pastEditDays);
        dayPicker->MaxDate = today;
        dayPicker->Enabled = services_->getSettings().pastEditDays > 0;
        updatingDayPicker = false;
    }

    void OnDateChanged(Object^, EventArgs^) {
        if (!updatingDayPicker && statsList != nullptr) RefreshData();
    }

    void OnSaveSettings(Object^, EventArgs^) {
        if (timezoneBox->SelectedIndex < 0) return;
        try {
            auto settings = services_->getSettings();
            settings.timeZoneId = Native(zoneChoices[timezoneBox->SelectedIndex]->Id);
            settings.pastEditDays = pastDaysBox->SelectedIndex == 1 ? 7 :
                (pastDaysBox->SelectedIndex == 2 ? 30 : 0);
            auto run = Microsoft::Win32::Registry::CurrentUser->CreateSubKey(
                L"Software\\Microsoft\\Windows\\CurrentVersion\\Run");
            if (autostartBox->Checked) {
                run->SetValue(L"HabitTracker", L"\"" + Application::ExecutablePath + L"\"");
            } else {
                run->DeleteValue(L"HabitTracker", false);
            }
            delete run;
            settings.startAtLogin = autostartBox->Checked;
            services_->saveSettings(settings);
            services_->setSetting(L"close_to_tray", trayBox->Checked ? L"1" : L"0");
            const bool systemTheme = systemThemeBox->Checked;
            const bool wanted = systemTheme ? Theme::SystemPrefersDark() : themeToggle->Checked;
            const bool themeChanged = wanted != Theme::Dark;
            services_->setSetting(L"theme", systemTheme ? L"system" : (themeToggle->Checked ? L"dark" : L"light"));
            SyncDayPicker();
            RefreshData();
            if (themeChanged) {
                // Пересоздание контролов давало артефакты, поэтому применяем тему автоматическим перезапуском.
                services_->setSetting(L"theme", wanted ? L"dark" : L"light");
                Application::Restart();
                return;
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось сохранить настройки.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        } catch (Exception^) {
            MessageBox::Show(this, L"Не удалось изменить автозапуск Windows.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void RefreshData() {
        try {
            services_->purgeExpiredDeletes(UtcText(DateTime::UtcNow));
            const auto pending = services_->listPendingDeletes();
            deleteButton->Enabled = pending.empty();
            hasPendingUndo = !pending.empty();
            if (hasPendingUndo) {
                undoButton->Tag = Managed(pending.front().id);
                undoDeadline = DateTime::Parse(Managed(pending.front().untilUtc),
                    System::Globalization::CultureInfo::InvariantCulture,
                    System::Globalization::DateTimeStyles::RoundtripKind);
            } else {
                undoButton->Tag = nullptr;
            }
            deleteTimer->Enabled = hasPendingUndo;
            UpdateUndoCountdown();
            todayList->Items->Clear();
            allList->Items->Clear();
            String^ selectedStatsId = statsList->SelectedItems->Count > 0 ?
                safe_cast<String^>(statsList->SelectedItems[0]->Tag) : nullptr;
            refreshingStats = true;
            statsList->Items->Clear();
            auto today = CurrentLocalDate();
            auto selectedDate = dayPicker->Value.Date;
            const auto day = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            const auto selectedDay = habit::toDayNumber({selectedDate.Year,
                static_cast<unsigned>(selectedDate.Month), static_cast<unsigned>(selectedDate.Day)});
            const auto items = services_->listAll();
            int dueCount = 0;
            int doneCount = 0;
            for (const auto& record : items) {
                auto name = Managed(record.name);
                auto schedule = ScheduleText(record.schedule);
                auto start = habit::fromDayNumber(record.schedule.start);
                auto startText = String::Format(L"{0:D2}.{1:D2}.{2:D4}", start.day, start.month, start.year);
                auto allRow = gcnew ListViewItem(name);
                allRow->Tag = Managed(record.id);
                allRow->SubItems->Add(schedule);
                allRow->SubItems->Add(record.active ? L"Активна" : L"Отключена");
                allRow->SubItems->Add(startText);
                allRow->BackColor = allList->Items->Count % 2 == 0 ? Theme::Surface() : Theme::SurfaceAlt();
                allList->Items->Add(allRow);
                const auto completions = services_->listCompletions(record.id);
                const auto week = services_->summarize(record.schedule, completions, day - 6, day, day);
                const auto monthStart = habit::toDayNumber({today.Year,
                    static_cast<unsigned>(today.Month), 1});
                const auto month = services_->summarize(record.schedule, completions, monthStart, day, day);
                auto statsRow = gcnew ListViewItem(name);
                statsRow->Tag = Managed(record.id);
                statsRow->SubItems->Add(Convert::ToString(services_->currentStreak(record.schedule, completions, day)));
                statsRow->SubItems->Add(Convert::ToString(services_->bestStreak(record.schedule, completions, day)));
                statsRow->SubItems->Add(SummaryText(week));
                statsRow->SubItems->Add(SummaryText(month));
                statsRow->BackColor = statsList->Items->Count % 2 == 0 ? Theme::Surface() : Theme::SurfaceAlt();
                statsList->Items->Add(statsRow);
                if (record.active && services_->isDue(record.schedule, selectedDay)) {
                    ++dueCount;
                    const bool completed = completions.count(selectedDay) != 0;
                    if (completed) ++doneCount;
                    auto todayRow = gcnew ListViewItem(name);
                    todayRow->Tag = Managed(record.id);
                    todayRow->SubItems->Add(completed ? L"Выполнено" : L"Ожидается");
                    todayRow->SubItems->Add(schedule);
                    todayRow->SubItems->Add(String::Format(L"{0} дн.",
                        services_->currentStreak(record.schedule, completions, day)));
                    todayRow->SubItems->Add(WeekText(week));
                    todayRow->BackColor = todayList->Items->Count % 2 == 0 ? Theme::Surface() : Theme::SurfaceAlt();
                    if (!completed) {
                        if (boldRowFont == nullptr) boldRowFont = gcnew Drawing::Font(todayList->Font, FontStyle::Bold);
                        todayRow->Font = boldRowFont;
                        todayRow->ForeColor = Theme::Warn();
                    } else {
                        todayRow->ForeColor = Theme::OK();
                    }
                    todayList->Items->Add(todayRow);
                }
            }
            const bool showingToday = selectedDate == today;
            todayEmpty->Visible = todayList->Items->Count == 0;
            allEmpty->Visible = allList->Items->Count == 0;
            statsEmpty->Visible = statsList->Items->Count == 0;
            dayTitle->Text = showingToday ? L"Запланировано сегодня" :
                String::Format(L"Запланировано на {0:dd.MM.yyyy}", selectedDate);
            const int dayPercent = dueCount > 0 ? static_cast<int>(100.0 * doneCount / dueCount + 0.5) : 0;
            todayCount->Text = showingToday ?
                String::Format(L"Выполнено {0} из {1} · {2}%", doneCount, dueCount, dayPercent) :
                String::Format(L"{0:dd.MM.yyyy}: {1} из {2} · {3}%", selectedDate, doneCount, dueCount, dayPercent);
            todayCount->ForeColor = (dueCount > 0 && doneCount == dueCount) ? Theme::OK() : Theme::Warn();
            if (statsList->Items->Count > 0) {
                ListViewItem^ selected = statsList->Items[0];
                for each (ListViewItem ^ row in statsList->Items) {
                    if (selectedStatsId != nullptr &&
                        safe_cast<String^>(row->Tag) == selectedStatsId) {
                        selected = row;
                        break;
                    }
                }
                selected->Selected = true;
            }
            refreshingStats = false;
            UpdateHistory();
        } catch (const std::exception&) {
            refreshingStats = false;
            MessageBox::Show(this, L"Не удалось загрузить привычки из базы данных.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnAdd(Object^, EventArgs^) {
        auto dialog = gcnew HabitEditForm();
        Theme::Apply(dialog);
        dialog->SetDefaultStartDate(CurrentLocalDate());
        if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
            habit::HabitRecord record;
            record.id = Native(Guid::NewGuid().ToString(L"D"));
            ApplyDialog(record, dialog);
            try {
                services_->add(record);
                SaveDialogReminder(record.id, dialog);
                RefreshData();
            } catch (const std::exception&) {
                MessageBox::Show(this, L"Не удалось сохранить привычку. Проверьте данные и доступность базы.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
            }
        }
        delete dialog;
    }

    static void ApplyDialog(habit::HabitRecord& record, HabitEditForm^ dialog) {
        record.name = Native(dialog->HabitName);
        record.description = Native(dialog->Description);
        record.color = Native(dialog->ColorHex);
        auto date = dialog->StartDate;
        record.schedule.start = habit::toDayNumber({date.Year, static_cast<unsigned>(date.Month), static_cast<unsigned>(date.Day)});
        record.schedule.frequency = static_cast<habit::Frequency>(dialog->FrequencyIndex);
        record.schedule.weekdaysMask = static_cast<std::uint8_t>(dialog->WeekdayMask);
        record.schedule.intervalDays = dialog->IntervalDays;
    }

    void SaveDialogReminder(const std::wstring& habitId, HabitEditForm^ dialog) {
        habit::ReminderRecord reminder;
        const auto existing = services_->getReminder(habitId);
        reminder.id = existing ? existing->id : Native(Guid::NewGuid().ToString(L"D"));
        reminder.habitId = habitId;
        reminder.hour = dialog->ReminderHour;
        reminder.minute = dialog->ReminderMinute;
        reminder.enabled = dialog->ReminderEnabled;
        reminder.snoozeMinutes = dialog->SnoozeMinutes;
        services_->saveReminder(reminder);
    }

    void OnEdit(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(allList->SelectedItems[0]->Tag));
            for (auto record : services_->listAll()) {
                if (record.id != id) continue;
                auto dialog = gcnew HabitEditForm();
        Theme::Apply(dialog);
                dialog->LoadHabit(record);
                const auto existingReminder = services_->getReminder(id);
                if (existingReminder) dialog->LoadReminder(*existingReminder);
                if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
                    ApplyDialog(record, dialog);
                    services_->update(record);
                    SaveDialogReminder(record.id, dialog);
                    RefreshData();
                }
                delete dialog;
                return;
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить привычку.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnDetails(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(allList->SelectedItems[0]->Tag));
            auto local = CurrentLocalDate();
            const auto today = habit::toDayNumber({local.Year,
                static_cast<unsigned>(local.Month), static_cast<unsigned>(local.Day)});
            for (const auto& record : services_->listAll()) {
                if (record.id != id) continue;
                auto details = gcnew HabitDetailsForm(record, services_->getReminder(id),
                    services_->listCompletions(id), today);
        Theme::Apply(details);
                auto action = details->ShowDialog(this);
                delete details;
                if (action == System::Windows::Forms::DialogResult::Yes) OnEdit(nullptr, EventArgs::Empty);
                else if (action == System::Windows::Forms::DialogResult::No) OnDelete(nullptr, EventArgs::Empty);
                return;
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось открыть карточку привычки.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnMark(Object^, EventArgs^) { SetSelectedCompleted(true); }
    void OnUnmark(Object^, EventArgs^) { SetSelectedCompleted(false); }

    // Двойной щелчок по строке переключает отметку за выбранную дату.
    void OnTodayDoubleClick(Object^, EventArgs^) {
        if (todayList->SelectedItems->Count == 0) return;
        auto row = todayList->SelectedItems[0];
        const bool completed = row->SubItems->Count > 1 && row->SubItems[1]->Text == L"Выполнено";
        SetSelectedCompleted(!completed);
    }

    // Пробел делает то же самое — привычкой можно управлять без мыши.
    void OnTodayKeyDown(Object^, KeyEventArgs^ e) {
        if (e->KeyCode != Keys::Space) return;
        e->Handled = true;
        e->SuppressKeyPress = true;
        OnTodayDoubleClick(nullptr, EventArgs::Empty);
    }

    // Обучение открывается отдельным немодальным окном рядом с главным:
    // приложение остаётся доступным, шаги можно пробовать сразу.
    void OnShowTutorial(Object^, EventArgs^) {
        if (tutorialWindow != nullptr && !tutorialWindow->IsDisposed) {
            tutorialWindow->Activate();
            return;
        }
        tutorialWindow = gcnew TutorialForm();
        Theme::Apply(tutorialWindow);
        tutorialWindow->Owner = this;
        tutorialWindow->StepChanged += gcnew Action<int>(this, &MainForm::OnTutorialStep);
        tutorialWindow->FormClosed += gcnew FormClosedEventHandler(this, &MainForm::OnTutorialClosed);
        PositionTutorial();
        tutorialWindow->Show();
        tutorialWindow->Activate();
        OnTutorialStep(tutorialWindow->CurrentStep);
    }

    void OnTabButtonClick(Object^ sender, EventArgs^) {
        auto button = safe_cast<Button^>(sender);
        if (button->Tag != nullptr) SelectTab(safe_cast<int>(button->Tag));
    }

    void OnTabHostResize(Object^, EventArgs^) {
        if (tabs == nullptr || tabHost == nullptr) return;
        tabs->Bounds = Rectangle(0, -46, tabHost->Width + 8, tabHost->Height + 46);
    }

    void SelectTab(int index) {
        if (tabs == nullptr) return;
        if (index < 0 || index >= tabs->TabCount) return;
        tabs->SelectedIndex = index;
        UpdateTabStyles(index);
    }

    void OnTabChanged(Object^, EventArgs^) {
        UpdateTabStyles(tabs->SelectedIndex);
    }

    void UpdateTabStyles(int selected) {
        if (tabButtons == nullptr) return;
        for (int index = 0; index < tabButtons->Length; ++index) {
            auto button = tabButtons[index];
            if (button == nullptr) continue;
            const bool active = index == selected;
            button->BackColor = active ? (Theme::Dark ? Theme::Surface() : Color::White)
                                       : (Theme::Dark ? Theme::Page() : Color::FromArgb(240, 240, 240));
            button->ForeColor = active ? Theme::AccentInk() : Theme::Muted();
            button->Font = gcnew Drawing::Font(L"Segoe UI", 10, active ? FontStyle::Bold : FontStyle::Regular);
        }
    }

    // Шаг обучения открывает свою вкладку: 1 — «Сегодня», 2 — «Статистика», 3 — «Все привычки», 4 — «Настройки».
    void OnTutorialStep(int step) {
        if (tabs == nullptr) return;
        array<int>^ mapping = gcnew array<int>{0, 2, 1, 3};
        if (step >= 0 && step < mapping->Length) SelectTab(mapping[step]);
    }

    void OnTutorialClosed(Object^, FormClosedEventArgs^) {
        tutorialWindow = nullptr;
    }

    void OnHelpEnter(Object^, EventArgs^) {
        if (helpButton == nullptr) return;
        helpButton->BackColor = Color::FromArgb(74, 64, 145);
        helpButton->ForeColor = Color::FromArgb(198, 192, 236);
    }

    void OnHelpLeave(Object^, EventArgs^) {
        if (helpButton == nullptr) return;
        helpButton->BackColor = Color::FromArgb(58, 49, 120);
        helpButton->ForeColor = Color::FromArgb(152, 145, 205);
    }

    // Кнопка «?» держится в правом верхнем углу шапки при любом размере окна.
    void OnHeaderResize(Object^, EventArgs^) {
        if (helpButton == nullptr || helpButton->Parent == nullptr) return;
        auto parent = helpButton->Parent;
        helpButton->Left = parent->ClientSize.Width - helpButton->Width - 20;
        helpButton->Top = 28;
    }

    void PositionTutorial() {
        if (tutorialWindow == nullptr) return;
        auto area = Screen::FromControl(this)->WorkingArea;
        int x = this->Right + 12;
        if (x + tutorialWindow->Width > area.Right - 8) x = area.Right - tutorialWindow->Width - 8;
        if (x < area.Left + 8) x = area.Left + 8;
        int y = this->Top + 40;
        if (y + tutorialWindow->Height > area.Bottom - 8) y = area.Bottom - tutorialWindow->Height - 8;
        if (y < area.Top + 8) y = area.Top + 8;
        tutorialWindow->Location = Point(x, y);
    }

    // При первом запуске предлагаем короткое обучение; отметку храним в настройках.
    void OnFirstShown(Object^, EventArgs^) {
        OnHeaderResize(nullptr, EventArgs::Empty);
        AdjustAllColumns();
        AdjustStatsRows();
        try {
            if (services_->getSetting(L"onboarding_done", L"0") == L"1") return;
        } catch (const std::exception&) {
            return;
        }
        auto welcome = gcnew WelcomeForm();
        Theme::Apply(welcome);
        const auto answer = welcome->ShowDialog(this);
        delete welcome;
        if (answer == System::Windows::Forms::DialogResult::Yes) {
            OnShowTutorial(nullptr, EventArgs::Empty);
        }
        try {
            services_->setSetting(L"onboarding_done", L"1");
        } catch (const std::exception&) {
            // Если настройку сохранить не удалось, при следующем запуске спросим снова.
        }
    }

    void SetSelectedCompleted(bool completed) {
        if (todayList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(todayList->SelectedItems[0]->Tag));
            auto today = CurrentLocalDate();
            auto selectedDate = dayPicker->Value.Date;
            const auto selectedDay = habit::toDayNumber({selectedDate.Year,
                static_cast<unsigned>(selectedDate.Month), static_cast<unsigned>(selectedDate.Day)});
            const auto todayDay = habit::toDayNumber({today.Year,
                static_cast<unsigned>(today.Month), static_cast<unsigned>(today.Day)});
            services_->setCompleted(id, selectedDay, todayDay,
                services_->getSettings().pastEditDays, completed);
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось сохранить отметку. Проверьте доступность базы.",
                L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnDelete(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        const auto selected = allList->SelectedItems[0];
        const auto answer = MessageBox::Show(this,
            String::Format(L"Удалить привычку «{0}»? У вас будет 5 секунд на отмену.", selected->Text),
            L"Подтверждение удаления", MessageBoxButtons::YesNo, MessageBoxIcon::Warning);
        if (answer != System::Windows::Forms::DialogResult::Yes) return;
        try {
            services_->markPendingDelete(Native(safe_cast<String^>(selected->Tag)),
                UtcText(DateTime::UtcNow.AddSeconds(5)));
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось удалить привычку.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnUndoDelete(Object^, EventArgs^) {
        if (undoButton->Tag == nullptr) return;
        try {
            const bool restored = services_->undoPendingDelete(
                Native(safe_cast<String^>(undoButton->Tag)), UtcText(DateTime::UtcNow));
            RefreshData();
            if (!restored) MessageBox::Show(this, L"Время отмены уже истекло.",
                L"Удаление завершено", MessageBoxButtons::OK, MessageBoxIcon::Information);
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось отменить удаление.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnDeleteTimer(Object^, EventArgs^) {
        UpdateUndoCountdown();
        if (hasPendingUndo && (undoDeadline - DateTime::UtcNow).TotalSeconds <= 0) {
            hasPendingUndo = false;
            RefreshData();
        }
    }

    // Счётчик отмены обновляет только кнопку, не перестраивая списки.
    void UpdateUndoCountdown() {
        if (undoButton == nullptr) return;
        if (!hasPendingUndo) {
            undoButton->Text = L"Отменить удаление";
            undoButton->Enabled = false;
            if (deleteTimer != nullptr) deleteTimer->Stop();
            return;
        }
        const int seconds = Math::Max(0, static_cast<int>(
            Math::Ceiling((undoDeadline - DateTime::UtcNow).TotalSeconds)));
        undoButton->Enabled = seconds > 0;
        undoButton->Text = seconds > 0 ? String::Format(L"Отменить ({0} с)", seconds) : L"Отменить удаление";
    }

    // Перетаскивание строк мышью меняет порядок привычек, как вкладок в браузере.
    void OnAllListMouseDown(Object^, MouseEventArgs^ e) {
        auto item = allList->GetItemAt(e->X, e->Y);
        dragFromIndex = item == nullptr ? -1 : item->Index;
    }

    void OnAllListMouseUp(Object^, MouseEventArgs^ e) {
        if (dragFromIndex < 0) return;
        auto target = allList->GetItemAt(e->X, e->Y);
        const int from = dragFromIndex;
        dragFromIndex = -1;
        if (target == nullptr || target->Index == from) return;
        try {
            const auto id = Native(safe_cast<String^>(allList->Items[from]->Tag));
            const int direction = target->Index > from ? 1 : -1;
            const int steps = Math::Abs(target->Index - from);
            for (int step = 0; step < steps; ++step) {
                if (!services_->move(id, direction)) break;
            }
            RefreshData();
            for each (ListViewItem ^ row in allList->Items) {
                if (Native(safe_cast<String^>(row->Tag)) == id) {
                    row->Selected = true;
                    row->EnsureVisible();
                    break;
                }
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить порядок привычек.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnMoveUp(Object^, EventArgs^) { MoveSelected(-1); }
    void OnMoveDown(Object^, EventArgs^) { MoveSelected(1); }

    void MoveSelected(int direction) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка",
                MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        try {
            const auto id = Native(safe_cast<String^>(allList->SelectedItems[0]->Tag));
            if (!services_->move(id, direction)) return;
            RefreshData();
            for each (ListViewItem ^ row in allList->Items) {
                if (Native(safe_cast<String^>(row->Tag)) == id) {
                    row->Selected = true;
                    row->EnsureVisible();
                    break;
                }
            }
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить порядок привычек.", L"Ошибка",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void OnToggle(Object^, EventArgs^) {
        if (allList->SelectedItems->Count == 0) {
            MessageBox::Show(this, L"Выберите привычку в списке.", L"Подсказка", MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        auto selected = allList->SelectedItems[0];
        const bool active = selected->SubItems[2]->Text == L"Активна";
        try {
            services_->setActive(Native(safe_cast<String^>(selected->Tag)), !active);
            RefreshData();
        } catch (const std::exception&) {
            MessageBox::Show(this, L"Не удалось изменить состояние привычки.", L"Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }
};

} // namespace HabitTrackerApp









































