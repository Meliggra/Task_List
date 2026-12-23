#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "task.h"
#include "tasklist.h"

const int character_count_limit = 10000;
const char kStorageFile[] = "tasks.txt";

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
    Search_Task = 7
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


int main() {
    TaskList list;
    if (!list.load(kStorageFile)) {
        std::cout << "Файл задач не найден — начнём с пустого списка.\n";
    }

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
