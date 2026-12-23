#include "task.h"
#include<string>

Task::Task(int id, const std::string& title, const std::string& description) :
    id(id), title(title), description(description), done(false){}

int Task::getId() const {
    return id;
}

std::string Task::getTitle() const {
    return title;
}

std::string Task::getDescription() const {
    return description;
}

bool Task::isDone() const {
    return done;
}

void Task::setTitle(const std::string& new_title) {
    title = new_title;
}

void Task::setDescription(const std::string& new_description) {
    description = new_description;
}

void Task::markDone() {
    done = true;
}

std::string Task::toString() const {
    return std::to_string(id) + ". " + (done ? "[x] " : "[ ] ") + title;
}
