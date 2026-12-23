#include "mainwindow.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

const char kStorageFile[] = "tasks.txt";

// То же правило, что в консольной версии: '|' — разделитель в файле,
// поэтому в тексте он заменяется на пробел.
QString cleaned(const QString& text) {
    QString result = text;
    result.replace('|', ' ');
    return result.trimmed();
}

const char kStyle[] = R"(
QWidget { color: #1f2328; font-size: 14px; }
QMainWindow, QDialog, QMessageBox { background: #f7f7f8; }
QLabel { background: transparent; }

QLineEdit {
    background: white;
    border: 1px solid #d8dbe0;
    border-radius: 8px;
    padding: 8px 10px;
}
QLineEdit:focus { border-color: #4c8dff; }

QPushButton {
    background: white;
    border: 1px solid #d8dbe0;
    border-radius: 8px;
    padding: 8px 16px;
}
QPushButton:hover { background: #eef0f3; }
QPushButton:disabled { color: #a3a7ae; background: #f3f4f6; }
QPushButton#primary { background: #2f6fed; color: white; border: none; }
QPushButton#primary:hover { background: #2559c7; }
QPushButton#danger { color: #d13b3b; }
QPushButton#danger:disabled { color: #a3a7ae; }

QTabWidget::pane { border: none; background: transparent; }
QTabBar::tab {
    background: transparent;
    padding: 8px 18px;
    color: #6b7078;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:selected { color: #1f2328; border-bottom: 2px solid #2f6fed; }

QListWidget {
    background: white;
    border: 1px solid #e3e5e8;
    border-radius: 10px;
    outline: 0;
}
QListWidget::item { border-bottom: 1px solid #f0f1f3; }
QListWidget::item:selected { background: #e8f0fe; }

QStatusBar { color: #6b7078; }
)";

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Загрузка — та же, что в консольной версии. Нет файла — пустой список.
    list_.load(kStorageFile);

    qApp->setStyleSheet(kStyle);
    setWindowTitle("Список задач");
    resize(640, 700);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(20, 20, 20, 12);
    root->setSpacing(12);

    // Поиск
    search_ = new QLineEdit;
    search_->setPlaceholderText("Поиск по названию");
    search_->setClearButtonEnabled(true);
    root->addWidget(search_);

    // Добавление
    auto* addRow = new QHBoxLayout;
    addRow->setSpacing(8);
    title_ = new QLineEdit;
    title_->setPlaceholderText("Новая задача");
    description_ = new QLineEdit;
    description_->setPlaceholderText("Описание (необязательно)");
    addButton_ = new QPushButton("Добавить");
    addButton_->setObjectName("primary");
    addRow->addWidget(title_, 2);
    addRow->addWidget(description_, 2);
    addRow->addWidget(addButton_);
    root->addLayout(addRow);

    // Два блока: активные и выполненные
    tabs_ = new QTabWidget;
    tabs_->setDocumentMode(true);
    active_ = new QListWidget;
    completed_ = new QListWidget;
    for (QListWidget* widget : {active_, completed_}) {
        widget->setSelectionMode(QAbstractItemView::SingleSelection);
        widget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    }
    tabs_->addTab(active_, "Активные");
    tabs_->addTab(completed_, "Выполненные");
    root->addWidget(tabs_, 1);

    // Действия
    auto* actions = new QHBoxLayout;
    actions->setSpacing(8);
    completeButton_ = new QPushButton("Выполнено");
    editButton_ = new QPushButton("Редактировать");
    deleteButton_ = new QPushButton("Удалить");
    deleteButton_->setObjectName("danger");
    actions->addWidget(completeButton_);
    actions->addWidget(editButton_);
    actions->addStretch(1);
    actions->addWidget(deleteButton_);
    root->addLayout(actions);

    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);

    // Связи сигналов
    connect(addButton_, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(title_, &QLineEdit::returnPressed, this, &MainWindow::onAdd);
    connect(description_, &QLineEdit::returnPressed, this, &MainWindow::onAdd);
    connect(completeButton_, &QPushButton::clicked, this, &MainWindow::onComplete);
    connect(editButton_, &QPushButton::clicked, this, &MainWindow::onEdit);
    connect(deleteButton_, &QPushButton::clicked, this, &MainWindow::onDelete);
    connect(search_, &QLineEdit::textChanged, this, &MainWindow::refresh);
    connect(tabs_, &QTabWidget::currentChanged, this, &MainWindow::updateButtons);
    connect(active_, &QListWidget::itemSelectionChanged, this, &MainWindow::updateButtons);
    connect(completed_, &QListWidget::itemSelectionChanged, this, &MainWindow::updateButtons);
    connect(active_, &QListWidget::itemDoubleClicked, this, &MainWindow::onEdit);
    connect(completed_, &QListWidget::itemDoubleClicked, this, &MainWindow::onEdit);

    refresh();
}

QListWidget* MainWindow::currentList() const {
    return tabs_->currentIndex() == 0 ? active_ : completed_;
}

int MainWindow::selectedId() const {
    const QList<QListWidgetItem*> items = currentList()->selectedItems();
    if (items.isEmpty()) {
        return -1;
    }
    return items.first()->data(Qt::UserRole).toInt();
}

void MainWindow::fillList(QListWidget* widget, const std::vector<Task>& tasks) {
    widget->clear();

    for (std::size_t index = 0; index < tasks.size(); ++index) {
        const Task& task = tasks[index];

        const QString title = QString::fromStdString(task.getTitle()).toHtmlEscaped();
        const QString description = QString::fromStdString(task.getDescription()).toHtmlEscaped();

        QString html = "<span style='font-size:15px;'>" + title + "</span>";
        if (!description.isEmpty()) {
            html += "<br><span style='color:#8a8f98; font-size:12px;'>" + description + "</span>";
        }

        auto* item = new QListWidgetItem(widget);
        item->setData(Qt::UserRole, task.getId());

        auto* label = new QLabel(html);
        label->setTextFormat(Qt::RichText);
        label->setWordWrap(true);
        label->setContentsMargins(12, 9, 12, 9);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);

        item->setSizeHint(label->sizeHint());
        widget->setItemWidget(item, label);
    }
}

void MainWindow::refresh() {
    const std::string query = search_->text().trimmed().toStdString();

    std::vector<Task> active;
    std::vector<Task> completed;

    if (query.empty()) {
        active = list_.getActive();
        completed = list_.getCompleted();
    } else {
        // Поиск делает TaskList, окно только раскладывает результат по вкладкам.
        const std::vector<Task> found = list_.search(query);
        for (std::size_t index = 0; index < found.size(); ++index) {
            if (found[index].isDone()) {
                completed.push_back(found[index]);
            } else {
                active.push_back(found[index]);
            }
        }
    }

    fillList(active_, active);
    fillList(completed_, completed);

    tabs_->setTabText(0, QString("Активные (%1)").arg(active.size()));
    tabs_->setTabText(1, QString("Выполненные (%1)").arg(completed.size()));
    updateButtons();
}

void MainWindow::updateButtons() {
    const bool hasSelection = selectedId() >= 0;
    const bool onActiveTab = tabs_->currentIndex() == 0;

    completeButton_->setEnabled(hasSelection && onActiveTab);
    editButton_->setEnabled(hasSelection);
    deleteButton_->setEnabled(hasSelection);
}

void MainWindow::persist() {
    if (!list_.save(kStorageFile)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить задачи в файл.");
    }
}

void MainWindow::onAdd() {
    const QString title = cleaned(title_->text());
    if (title.isEmpty()) {
        statusBar()->showMessage("Название не может быть пустым", 3000);
        title_->setFocus();
        return;
    }
    const QString description = cleaned(description_->text());

    const int id = list_.add(title.toStdString(), description.toStdString());
    persist();

    title_->clear();
    description_->clear();
    title_->setFocus();
    refresh();
    statusBar()->showMessage(QString("Задача добавлена (id %1)").arg(id), 3000);
}

void MainWindow::onComplete() {
    const int id = selectedId();
    if (id < 0) {
        return;
    }

    if (list_.completeTask(id)) {
        persist();
        refresh();
        statusBar()->showMessage("Задача отмечена выполненной", 3000);
    } else {
        statusBar()->showMessage("Задача не найдена", 3000);
    }
}

void MainWindow::onDelete() {
    const int id = selectedId();
    if (id < 0) {
        return;
    }

    const auto answer = QMessageBox::question(
        this, "Удаление", "Удалить выбранную задачу?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    if (list_.remove(id)) {
        persist();
        refresh();
        statusBar()->showMessage("Задача удалена", 3000);
    } else {
        statusBar()->showMessage("Задача не найдена", 3000);
    }
}

void MainWindow::onEdit() {
    const int id = selectedId();
    if (id < 0 || !list_.contains(id)) {
        return;
    }

    // Текущие значения для подстановки в поля диалога
    QString currentTitle;
    QString currentDescription;
    const std::vector<Task> all = list_.getAll();
    for (std::size_t index = 0; index < all.size(); ++index) {
        if (all[index].getId() == id) {
            currentTitle = QString::fromStdString(all[index].getTitle());
            currentDescription = QString::fromStdString(all[index].getDescription());
            break;
        }
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Редактирование задачи");
    dialog.setMinimumWidth(440);

    auto* titleEdit = new QLineEdit(currentTitle);
    auto* descriptionEdit = new QLineEdit(currentDescription);

    auto* form = new QFormLayout;
    form->setSpacing(10);
    form->addRow("Название", titleEdit);
    form->addRow("Описание", descriptionEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Save)->setObjectName("primary");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 20, 20, 16);
    layout->setSpacing(16);
    layout->addLayout(form);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString newTitle = cleaned(titleEdit->text());
    if (newTitle.isEmpty()) {
        statusBar()->showMessage("Редактирование отменено: название не может быть пустым", 4000);
        return;
    }
    const QString newDescription = cleaned(descriptionEdit->text());

    if (list_.editTask(id, newTitle.toStdString(), newDescription.toStdString())) {
        persist();
        refresh();
        statusBar()->showMessage("Задача обновлена", 3000);
    } else {
        statusBar()->showMessage("Задача не найдена", 3000);
    }
}
