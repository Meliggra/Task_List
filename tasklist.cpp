#include "tasklist.h"
#include <string>
#include <vector>
#include <cstddef>
#include <fstream>
#include <cctype>
const int start_id = 1;

TaskList::TaskList() : next_id(start_id) {}

void TaskList::addLoadedTask(const Task& task) {
    task_list.push_back(task);
    if (task.getId() >= next_id) {
        next_id = task.getId() + 1;
    }
}

bool TaskList::save(const std::string& filename) const {
    std::ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    for (std::size_t index = 0; index < task_list.size(); ++index) {
        const Task& task = task_list[index];
        int status = 0;
        if (task.isDone()) {
            status = 1;
        } else {
            status = 0;
        }
        out << task.getId() << '|' << status << '|' << task.getTitle() << '|' << task.getDescription() << '\n';
    }
    return static_cast<bool>(out);
}

bool TaskList::load(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    task_list.clear();
    next_id = 1;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }

        std::size_t p1 = line.find('|');
        if (p1 == std::string::npos) {
            continue;
        }
        std::size_t p2 = line.find('|', p1 + 1);
        if (p2 == std::string::npos) {
            continue;
        }
        std::size_t p3 = line.find('|', p2 + 1);
        if (p3 == std::string::npos) {
            continue;
        }

        std::string id_str = line.substr(0, p1);
        std::string status_str = line.substr(p1 + 1, p2 - (p1 + 1));
        std::string title = line.substr(p2 + 1, p3 - (p2 + 1));
        std::string description = line.substr(p3 + 1);

        if (title.empty()) {
            continue;
        }

        int id = 0;
        int status = 0;
        try {
            std::size_t parsed_id = 0;
            std::size_t parsed_status = 0;
            id = std::stoi(id_str, &parsed_id);
            status = std::stoi(status_str, &parsed_status);
            if (parsed_id != id_str.size() || parsed_status != status_str.size()) {
                continue;
            }
        } catch (...) {
            continue;
        }

        if (id <= 0 || (status != 0 && status != 1)) {
            continue;
        }

        Task task(id, title, description);
        if (status == 1) {
            task.markDone();
        }
        addLoadedTask(task);
    }

    return true;
}

int TaskList::add(const std::string& title, const std::string& description) {
    int id = next_id;
    task_list.push_back(Task(id, title, description));
    ++next_id;
    return id;
}

int TaskList::findIndex(int id) const {
    for (std::size_t index = 0; index < task_list.size(); ++index) {
        if (task_list[index].getId() == id) {
            return static_cast<int>(index);
        }
    }

    return -1;
}

bool TaskList::remove(int id) {
    int index_for_remove = findIndex(id);

    if (index_for_remove == -1) {
        return false;
    }

    task_list.erase(task_list.begin() + index_for_remove);
    return true;
}

bool TaskList::completeTask(int id) {
    int task_index = findIndex(id);

    if (task_index == -1) {
        return false;
    }

    task_list[task_index].markDone();
    return true;
}

std::vector<Task> TaskList::getAll() const { /* вывод всех задач бтв когда-нибудь пригодится*/
    return task_list;
}

std::vector<Task> TaskList::getActive() const {
    std::vector<Task> active_tasks;

    for (std::size_t index = 0; index < task_list.size(); ++index) {
        if (!task_list[index].isDone()) {
            active_tasks.push_back(task_list[index]);
        }
    }

    return active_tasks;
}

std::vector<Task> TaskList::getCompleted() const {
    std::vector<Task> completed_tasks;

    for (std::size_t index = 0; index < task_list.size(); ++index) {
        if (task_list[index].isDone()) {
            completed_tasks.push_back(task_list[index]);
        }
    }

    return completed_tasks;
}

std::string TaskList::toLowerCopy(const std::string& text) {
    std::string result = text;
    for (std::size_t index = 0; index < result.size(); ++index) {
        result[index] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(result[index]))
            );
    }
    return result;
}

std::vector<Task> TaskList::search(const std::string& query) const {
    std::vector<Task> matches;
    if (query.empty()) {
        return matches;
    }

    const std::string lowered_query = toLowerCopy(query);

    for (std::size_t index = 0; index < task_list.size(); ++index) {
        const std::string lowered_title = toLowerCopy(task_list[index].getTitle());
        if (lowered_title.find(lowered_query) != std::string::npos) {
            matches.push_back(task_list[index]);
        }
    }

    return matches;
}

bool TaskList::editTask(int id, const std::string& new_title, const std::string& new_description) {
    for (std::size_t index = 0; index < task_list.size(); ++index) {
        if (task_list[index].getId() == id) {
            task_list[index].setTitle(new_title);
            task_list[index].setDescription(new_description);
            return true;
        }
    }
    return false;
}

bool TaskList::contains(int id) const {
    for (std::size_t index = 0; index < task_list.size(); ++index) {
        if (task_list[index].getId() == id) {
            return true;
        }
    }
    return false;
}
