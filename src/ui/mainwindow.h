#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "controller/controller.h"
#include "repository/repository.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QSpinBox>
#include <QString>
#include <QTableWidget>
#include <memory>
#include <vector>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Controller& ctrl,
                        const QString& storageDescription = QString(),
                        QWidget* parent = nullptr);
    ~MainWindow() override = default;

private:
    Controller& controller;
    std::unique_ptr<Repository> ownedRepo;

    QTableWidget* table = nullptr;

    QLineEdit* nameInput = nullptr;
    QLineEdit* typeInput = nullptr;
    QSpinBox* quantityInput = nullptr;
    QDoubleSpinBox* priceInput = nullptr;

    QPushButton* addButton = nullptr;
    QPushButton* updateButton = nullptr;
    QPushButton* removeButton = nullptr;
    QPushButton* undoButton = nullptr;
    QPushButton* redoButton = nullptr;

    QComboBox* filterTypeBox = nullptr;
    QSpinBox* filterQtyMin = nullptr;
    QDoubleSpinBox* filterMaxPrice = nullptr;
    QComboBox* filterModeBox = nullptr;
    QPushButton* filterButton = nullptr;
    QPushButton* clearFilterButton = nullptr;

    QLabel* storageStatusLabel = nullptr;

    void setupMenuBar();
    void setupUI();
    void setupStatusBar(const QString& storageDescription);
    void connectSignals();

    void refreshTable(const std::vector<Item>& items);
    void refreshInventoryView();
    void populateInputsFromRow(int row);
    void updateFilterTypes();
    void updateUndoRedoState();
    void updateStorageStatus(const QString& description);

    void performUndo();
    void performRedo();
    void applyFilters();
    void clearFilters();

    void openStorageFile();
    void createStorageFile();
    void exportInventory(bool asCsv);
    void switchRepository(std::unique_ptr<Repository> newRepo, const QString& description);

    Item getInputItem() const;
};

#endif // MAINWINDOW_H
