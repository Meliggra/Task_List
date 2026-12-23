#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <vector>
#include "task.h"
#include "tasklist.h"

class QLineEdit;
class QListWidget;
class QPushButton;
class QTabWidget;

// Окно только вызывает методы TaskList и показывает результат.
// Никакой логики хранения/поиска здесь нет.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onAdd();
    void onComplete();
    void onEdit();
    void onDelete();
    void refresh();
    void updateButtons();

private:
    QListWidget* currentList() const;
    int selectedId() const;
    void fillList(QListWidget* widget, const std::vector<Task>& tasks);
    void persist();

    TaskList list_;

    QLineEdit* search_;
    QLineEdit* title_;
    QLineEdit* description_;
    QPushButton* addButton_;
    QTabWidget* tabs_;
    QListWidget* active_;
    QListWidget* completed_;
    QPushButton* completeButton_;
    QPushButton* editButton_;
    QPushButton* deleteButton_;
};

#endif // MAINWINDOW_H
