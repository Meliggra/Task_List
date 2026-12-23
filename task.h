#ifndef TASK_H
#define TASK_H

#include <string>
#include <vector>

class Task
{
private:
    int id;
    std::string title;
    std::string description;
    bool done;
public:
    Task(int id, const std::string& title, const std::string& description);

    int getId() const;
    std::string getTitle() const;
    std::string getDescription() const;
    bool isDone() const;

    void setTitle(const std::string& new_title);
    void setDescription(const std::string& new_description);
    void markDone();

    std::string toString() const;
};

#endif // TASK_H
