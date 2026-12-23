#ifndef TASKLIST_H
#define TASKLIST_H
#include "task.h"
#include <vector>
#include <string>

class TaskList
{
private:
    std::vector<Task> task_list;
    int next_id;

    int findIndex(int id) const;

    void addLoadedTask(const Task& task);
    static std::string toLowerCopy(const std::string& text);
public:
    TaskList();

    int add(const std::string& title, const std::string& description);
    bool remove(int id);
    bool completeTask(int id);
    bool editTask(int id, const std::string& new_title, const std::string& new_description);

    std::vector<Task> getAll() const;
    std::vector<Task> getActive() const;
    std::vector<Task> getCompleted() const;
    std::vector<Task> search(const std::string& query) const;

    bool save(const std::string& filename) const;
    bool load(const std::string& filename);

    bool contains(int id) const;
};

#endif // TASKLIST_H
