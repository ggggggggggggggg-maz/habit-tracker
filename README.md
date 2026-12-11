# Трекер привычек

Настольное приложение для Windows 11 на C++/CLI и Windows Forms. Календарные правила и SQLite вынесены в нативные библиотеки C++17. Интерфейс русский, данные остаются на компьютере, сеть и учётная запись не нужны.

## Возможности

- Привычки с описанием, цветом, датой начала и тремя типами расписания; редактирование, отключение, порядок и удаление с пятисекундной отменой.
- Отметки за сегодня или разрешённые прошлые дни, серии, недельная и месячная сводка, график и история по датам.
- Карточка привычки с параметрами, историей и настройками напоминания.
- Напоминание в заданное локальное время, действие «Выполнено» или откладывание на 5/10/15/30 минут. Закрытие главного окна оставляет приложение в трее. Автозапуск включается в настройках и по умолчанию выключен.
- Выбор часового пояса Windows; сохранённые даты отметок при смене пояса не переписываются.

## Запуск и сборка

Для запуска готовой версии распакуйте архив целиком и откройте `preview/HabitTracker.exe`. Нужны Windows 11 x64, .NET Framework 4.8 и [актуальный Microsoft Visual C++ Redistributable x64](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/). Приложение использует системную `winsqlite3.dll`; копировать её в папку приложения не нужно. Конфигурационный файл `HabitTracker.exe.config` должен лежать рядом с EXE: он включает масштабирование PerMonitorV2.

Для сборки откройте `HabitTracker.sln` в Visual Studio 2022 или новее с компонентом C++/CLI, targeting pack .NET Framework 4.8 и Windows SDK. Локально проект собран MSVC v145. Команды:

```bat
run-tests.cmd Debug
run-tests.cmd Release
```

`run-tests.cmd` собирает решение x64 и запускает оба тестовых EXE. Для MSVC v143 на машине с Visual Studio 2022 задайте `HT_TOOLSET=v143` перед запуском. GitHub Actions настроен на `windows-2025` и v143; удалённый запуск workflow ещё не подтверждён.

## Данные и обновление

Release хранит базу в `%LOCALAPPDATA%\HabitTracker\habits.db`. Debug использует отдельную базу в `build\Debug\debug-data\habits.db`. При обновлении EXE база Release остаётся на месте; миграция схемы выполняется при запуске. Перед установкой новой версии можно скопировать `habits.db` как резервную копию.

База не зашифрована. Доступ ограничивают права пользователя Windows. Приложение не передаёт названия привычек и статистику сторонним сервисам; телеметрии нет.

## Документация

- [Руководство пользователя](docs/USER_GUIDE.md)
- [Архитектура и данные](docs/ARCHITECTURE.md)
- [Vision & Scope](docs/VISION_AND_SCOPE.md)
- [Требования](docs/REQUIREMENTS.md)
- [План тестирования](docs/TEST_PLAN.md)
- [Отчёт о проверках](docs/TEST_REPORT.md)
- [Соответствие ТЗ](docs/TRACEABILITY.md)
- [Отчёт по спринтам и Definition of Done](docs/SPRINT_REPORT.md)
- [История версий](docs/CHANGELOG.md)
- [Состояние и ограничения](docs/STATUS.md)

## Скриншоты

| Экран | Изображение |
|---|---|
| Сегодня: выполнено, процент и недельная сводка | ![Сегодня](docs/screenshots/06-today-status.png) |
| Все привычки | ![Все привычки](docs/screenshots/02-all-habits.png) |
| Статистика: серии, неделя, месяц, график | ![Статистика](docs/screenshots/03-stats.png) |
| Карточка привычки: полная история по дням | ![Карточка](docs/screenshots/07-habit-card.png) |

## Проверки

```text
run-tests.cmd Release
PASS: 26 domain checks
PASS: SQLite habits, completions, editing and undoable deletion
All current checks passed.
```

Тест-план содержит 68 кейсов; фактически пройдено 36, остальные отмечены как не выполненные
или не проверявшиеся — подробности в [TEST_PLAN.md](docs/TEST_PLAN.md) и [TEST_REPORT.md](docs/TEST_REPORT.md).

