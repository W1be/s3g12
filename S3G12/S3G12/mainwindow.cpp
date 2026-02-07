#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QMessageBox>
#include <QSqlError>
#include <QAbstractItemView>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // --- Подключение SQLite ---
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("items.db");

    if (!db.open()) {
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть базу данных");
        return;
    }

    // --- Создание таблицы ---
    QSqlQuery query;
    query.exec(
        "CREATE TABLE IF NOT EXISTS items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT,"
        "type TEXT,"
        "year INTEGER)"
    );

    // --- Добавляем тестовые данные, если таблица пустая ---
    query.exec("SELECT COUNT(*) FROM items");
    if (query.next() && query.value(0).toInt() == 0) {
        query.exec("INSERT INTO items (name, type, year) VALUES ('computer', 'PC', 2020)");
        query.exec("INSERT INTO items (name, type, year) VALUES ('Radio', 'radio', 2025)");
    }

    // --- Модель ---
    model = new QSqlTableModel(this);
    model->setTable("items");
    model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    model->select();

    ui->tableView->setModel(model);

    // --- Настройка таблицы ---
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // --- Ползунок сортировки ---
    ui->sortSlider->setMinimum(0);
    ui->sortSlider->setMaximum(2);
    ui->sortSlider->setValue(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------- СОРТИРОВКА ----------
void MainWindow::on_sortSlider_valueChanged(int value)
{
    switch (value) {
    case 0:
        ui->sortLabel->setText("Сортировка: по году");
        model->setSort(3, Qt::AscendingOrder); // year
        break;

    case 1:
        ui->sortLabel->setText("Сортировка: по названию");
        model->setSort(1, Qt::AscendingOrder); // name
        break;

    case 2:
        ui->sortLabel->setText("Сортировка: по категории");
        model->setSort(2, Qt::AscendingOrder); // type
        break;
    }

    model->select();
}

// ---------- ДОБАВИТЬ ----------
void MainWindow::on_addButton_clicked()
{
    model->insertRow(model->rowCount());
}

// ---------- УДАЛИТЬ ----------
void MainWindow::on_deleteButton_clicked()
{
    QModelIndex index = ui->tableView->currentIndex();

    if (!index.isValid()) {
        QMessageBox::warning(this, "Ошибка", "Выберите строку для удаления");
        return;
    }

    model->removeRow(index.row());
}

// ---------- ИЗМЕНИТЬ ----------
void MainWindow::on_editButton_clicked()
{
    QModelIndex index = ui->tableView->currentIndex();

    if (!index.isValid()) {
        QMessageBox::warning(this, "Ошибка", "Выберите строку для изменения");
        return;
    }

    ui->tableView->setEditTriggers(QAbstractItemView::DoubleClicked);
    ui->tableView->edit(index);
}

// ---------- СОХРАНИТЬ ----------
void MainWindow::on_saveButton_clicked()
{
    if (!model->submitAll()) {
        QMessageBox::critical(this, "Ошибка",
                              "Ошибка сохранения:\n" +
                              model->lastError().text());
    } else {
        QMessageBox::information(this, "Успех", "Изменения сохранены");
        ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    }
}
