#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QShortcut>
#include "controller.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Controller& ctrl, QWidget *parent = nullptr);
    ~MainWindow();

private:
    Controller& controller;

    QTableWidget* table;

    QLineEdit* nameInput;
    QLineEdit* typeInput;
    QSpinBox* quantityInput;
    QDoubleSpinBox* priceInput;

    QPushButton* addButton;
    QPushButton* updateButton;
    QPushButton* removeButton;

    QComboBox* filterTypeBox;
    QSpinBox* filterQtyMin;
    QDoubleSpinBox* filterMaxPrice;
    QPushButton* filterButton;

    void setupUI();
    void connectSignals();
    void refreshTable(const std::vector<Item>& items);
    Item getInputItem() const;
};

#endif // MAINWINDOW_H
