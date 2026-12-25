#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "task.h"
#include "tasklist.h"
#include <chrono>
#include "pomodoro.h"
#include <thread>
#include <atomic>

// TODO(Pomodoro): Исправить поведение Enter при пропуске фазы / паузе цикла.
// Симптом: при нажатии Enter отсчёт может допечатать строку / потребовать
// повторного Enter или перехватить ввод следующим шагом (особенно после
// «Продолжить цикл? (1 - да, 0 - стоп)»).


const int character_count_limit = 10000;
const char kStorageFile[] = "tasks.txt";
constexpr int kSecondsInMinute = 60;

std::string sanitizePipe(std::string value) {
    std::replace(value.begin(), value.end(), '|', ' ');
    return value;
}

enum class MenuOptions {
    Exit = 0,
    Show_Active = 1,
    Show_Completed = 2,
    Add_Task = 3,
    Complete_Mark = 4,
    Delete_Task = 5,
    Edit_Task = 6,
    Search_Task = 7,
    Pomodoro = 8
};

enum class PomodoroMenuOptions {
    Exit = 0,
    Start_Timer = 1,
    Set_Durations = 2,
    Long_Break_Switch = 3,
    Restart_Timer = 4
};

void printMenu() {
    std::cout << "\n--- Здесь могла бы быть ваша реклама ---\n"
              << "1. Активные задачи\n"
              << "2. Выполненные задачи\n"
              << "3. Добавить задачу\n"
              << "4. Отметить выполненной\n"
              << "5. Удалить задачу\n"
              << "6. Редактировать задачу\n"
              << "7. Поиск по названию\n"
              << "8. Помодоро таймер\n"
              << "0. Выход\n"
              << "Выбор: ";
}

void printTasks(const std::vector<Task>& task_list) {
    if (task_list.empty()) {
        std::cout << "Список пуст" << '\n';
        return;
    }

    for (std::size_t index = 0; index < task_list.size(); ++index) {
        const Task& task = task_list[index];
        std::cout << task.toString() << '\n';
        if (!task.getDescription().empty()) {
            std::cout << "    " << task.getDescription() << '\n';
        }
    }
}

int readInt() {
    int value = 0;

    while(true) {
        if (std::cin >> value) {
            std::cin.ignore(character_count_limit, '\n');
            return value;
        }

        if (std::cin.eof()) {
            return 0;
        }

        std::cin.clear();
        std::cin.ignore(character_count_limit, '\n');
        std::cout << "Введите целое число" << '\n';
    }
}

std::string readLine() {
    std::string value;
    std::getline(std::cin, value);
    return value;
}

void printPomodoroStatus(const PomodoroTimer& timer) {
    std::cout << "\n[Pomodoro] Фаза: " << timer.getPhaseName()
              << " | секунд: " << timer.getPhaseSeconds() << '\n';
}

bool runCountdown(PomodoroTimer& timer) {
    int remaining = timer.getPhaseSeconds();
    if (remaining <= 0) {
        timer.finishCurrentPhase();
        return true;
    }

    std::atomic<bool> skipped{false};
    std::atomic<bool> finished{false};

    std::thread input_thread([&]() {
        std::string dummy;
        std::getline(std::cin, dummy);
        if (!finished.load()) {
            skipped.store(true);
        }
    });

    while (remaining > 0 && !skipped.load()) {
        int mins = remaining / kSecondsInMinute;
        int secs = remaining % kSecondsInMinute;
        std::cout << "\r[" << timer.getPhaseName() << "] Осталось: "
                  << (mins < 10 ? "0" : "") << mins << ":"
                  << (secs < 10 ? "0" : "") << secs
                  << "  (Enter - пропустить)" << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        --remaining;
    }

    finished.store(true);
    std::cout << '\n';

    if (skipped.load()) {
        if (input_thread.joinable()) {
            input_thread.join();
        }
        timer.finishCurrentPhase();
        std::cout << "Фаза пропущена. Переход к фазе: " << timer.getPhaseName() << '\n';
        return false;
    }

    if (input_thread.joinable()) {
        input_thread.detach();
    }

    timer.finishCurrentPhase();
    std::cout << "Время вышло, переход к фазе: " << timer.getPhaseName() << '\n';
    return true;
}

void runPomodoroCycle(PomodoroTimer& timer) {
    std::cout << "Сколько сессий (фокус + перерыв) провести? ";
    int target_sessions = readInt();
    if (target_sessions <= 0) {
        std::cout << "Количество сессий должно быть больше 0.\n";
        return;
    }

    int completed_sessions = 0;
    bool focus_done_in_session = false;

    while (completed_sessions < target_sessions) {
        std::string current_phase = timer.getPhaseName();
        std::cout << "\n--- Фаза: " << current_phase
                  << " (" << timer.getPhaseSeconds() << " сек.)"
                  << " | Сессия " << (completed_sessions + 1) << "/" << target_sessions << " ---\n";

        bool completed_naturally = runCountdown(timer);

        if (current_phase == "Фокус") {
            focus_done_in_session = true;
        } else if (focus_done_in_session) {
            ++completed_sessions;
            focus_done_in_session = false;
            std::cout << "Сессия " << completed_sessions << "/" << target_sessions
                      << " (фокус + перерыв) завершена.\n";

            if (completed_sessions >= target_sessions) {
                std::cout << "План выполнен: завершено сессий " << completed_sessions << ".\n";
                return;
            }
        }

        if (!completed_naturally) {
            std::cout << "Продолжить цикл со следующей фазой? (1 - да, 0 - стоп): ";
            if (readInt() != 1) {
                std::cout << "Цикл Pomodoro остановлен.\n";
                return;
            }
        }

        std::cout << "Следующая фаза: " << timer.getPhaseName()
                  << ". Нажмите Enter для остановки цикла или подождите 3 сек. для старта...\n";

        std::atomic<bool> stop_requested{false};
        std::atomic<bool> wait_done{false};
        std::thread pause_thread([&]() {
            std::string dummy;
            std::getline(std::cin, dummy);
            if (!wait_done.load()) {
                stop_requested.store(true);
            }
        });

        for (int i = 3; i > 0 && !stop_requested.load(); --i) {
            std::cout << "\rСтарт через " << i << "..." << std::flush;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        wait_done.store(true);
        std::cout << '\n';

        if (stop_requested.load()) {
            if (pause_thread.joinable()) {
                pause_thread.join();
            }
            std::cout << "Цикл Pomodoro остановлен.\n";
            return;
        }

        if (pause_thread.joinable()) {
            pause_thread.detach();
        }
    }
}

void runPomodoroMenu(PomodoroTimer& timer, TaskList& list) {
    while (true) {
        printPomodoroStatus(timer);
        std::cout << "1. Запустить таймер\n"
                  << "2. Задать длительности (в минутах)\n"
                  << "3. Включить длинный перерыв\n"
                  << "4. Сбросить таймер\n"
                  << "0. Назад\n"
                  << "Выбор: ";

        PomodoroMenuOptions command = static_cast<PomodoroMenuOptions>(readInt());

        switch (command) {
        case PomodoroMenuOptions::Exit:
            return;

        case PomodoroMenuOptions::Start_Timer: {
            runPomodoroCycle(timer);
            break;
        }

        case PomodoroMenuOptions::Set_Durations: {
            std::cout << "Фокус (мин): ";
            int focus_min = readInt();
            std::cout << "Короткий перерыв (мин): ";
            int short_min = readInt();

            constexpr int kDefaultLongBreakMinutes = 15;
            int long_min = kDefaultLongBreakMinutes;
            if (timer.isLongBreakEnabled()) {
                std::cout << "Длинный перерыв (мин): ";
                long_min = readInt();
            }

            if (timer.setPhaseDuration(focus_min * kSecondsInMinute,
                                       short_min * kSecondsInMinute,
                                       long_min * kSecondsInMinute)) {
                std::cout << "Длительности обновлены\n";
            } else {
                std::cout << "Некорректные значения\n";
            }
            break;
        }

        case PomodoroMenuOptions::Long_Break_Switch:
            if (timer.enableLongBreak()) {
                std::cout << "Длинный перерыв включён\n";
            } else {
                std::cout << "Не удалось включить длинный перерыв\n";
            }
            break;

        case PomodoroMenuOptions::Restart_Timer:
            timer.reset();
            std::cout << "Таймер сброшен\n";
            break;

        default:
            std::cout << "Такой функции нет\n";
            break;
        }
    }

}

int main() {
    TaskList list;
    if (!list.load(kStorageFile)) {
        std::cout << "Файл задач не найден — начнём с пустого списка.\n";
    }

    PomodoroTimer pomodoro;
    MenuOptions choice = MenuOptions::Exit;

    do {
        printMenu();
        choice = static_cast<MenuOptions>(readInt());

        switch (choice) {
        case MenuOptions::Show_Active:
            printTasks(list.getActive());
            break;
        case MenuOptions::Show_Completed:
            printTasks(list.getCompleted());
            break;
        case MenuOptions::Add_Task: {
            std::cout << "Название: ";
            std::string title = sanitizePipe(readLine());
            if (title.empty()) {
                std::cout << "Название не может быть пустым\n";
                break;
            }

            std::cout << "Описание: ";
            std::string description = sanitizePipe(readLine());

            int id = list.add(title, description);
            list.save(kStorageFile);
            std::cout << "Задача добавлена с id: " << id << '\n';
            break;
        }
        case MenuOptions::Complete_Mark: {
            std::cout << "Введите id задачи: ";
            int id = readInt();

            if (list.completeTask(id)) {
                list.save(kStorageFile);
                std::cout << "Задача отмечена\n";
            } else {
                std::cout << "Задача не найдена\n";
            }
            break;
        }
        case MenuOptions::Delete_Task: {
            std::cout << "Введите id задачи: ";
            int id = readInt();

            if (list.remove(id)) {
                list.save(kStorageFile);
                std::cout << "Задача удалена\n";
            } else {
                std::cout << "Задача не найдена\n";
            }
            break;
        }
        case MenuOptions::Edit_Task: {
            std::cout << "Введите id задачи: ";
            int id = readInt();

            if (!list.contains(id)) {
                std::cout << "Задача не найдена\n";
                break;
            }

            std::cout << "Новое название: ";
            std::string new_title = sanitizePipe(readLine());
            if (new_title.empty()) {
                std::cout << "Редактирование отменено: название не может быть пустым\n";
                break;
            }

            std::cout << "Новое описание: ";
            std::string new_description = sanitizePipe(readLine());

            if (list.editTask(id, new_title, new_description)) {
                list.save(kStorageFile);
                std::cout << "Задача обновлена\n";
            } else {
                std::cout << "Задача не найдена\n";
            }
            break;
        }

        case MenuOptions::Search_Task: {
            std::cout << "Введите запрос для поиска: ";
            std::string query = readLine();
            if (query.empty()) {
                std::cout << "Пустой запрос\n";
                break;
            }

            printTasks(list.search(query));
            break;
        }

        case MenuOptions::Pomodoro:
            runPomodoroMenu(pomodoro, list);
            break;

        case MenuOptions::Exit:
            if (!list.save(kStorageFile)) {
                std::cout << "Предупреждение: не удалось сохранить задачи в файл.\n";
            }
            std::cout << "Выход...\n";
            break;
        default:
            std::cout << "Такой функции нет\n";
            break;
        }
    } while (choice != MenuOptions::Exit);
}
