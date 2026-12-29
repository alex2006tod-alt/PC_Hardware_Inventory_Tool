#include "mainwindow.h"
#include "filterstrategy.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

MainWindow::MainWindow(Controller& ctrl, QWidget *parent)
    : QMainWindow(parent), controller(ctrl)
{
    setupUI();
    connectSignals();
    refreshTable(controller.getAllItems());
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    QWidget* central = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    // Table
    table = new QTableWidget(this);
    table->setColumnCount(4);
    table->setHorizontalHeaderLabels({"Name", "Type", "Quantity", "Price"});
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLayout->addWidget(table);

    // Input fields
    QHBoxLayout* formLayout = new QHBoxLayout;
    nameInput = new QLineEdit; formLayout->addWidget(new QLabel("Name")); formLayout->addWidget(nameInput);
    typeInput = new QLineEdit; formLayout->addWidget(new QLabel("Type")); formLayout->addWidget(typeInput);
    quantityInput = new QSpinBox; quantityInput->setRange(0, 1000); formLayout->addWidget(new QLabel("Quantity")); formLayout->addWidget(quantityInput);
    priceInput = new QDoubleSpinBox; priceInput->setRange(0, 10000); priceInput->setDecimals(2); formLayout->addWidget(new QLabel("Price")); formLayout->addWidget(priceInput);
    mainLayout->addLayout(formLayout);

    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout;
    addButton = new QPushButton("Add"); buttonLayout->addWidget(addButton);
    updateButton = new QPushButton("Update"); buttonLayout->addWidget(updateButton);
    removeButton = new QPushButton("Remove"); buttonLayout->addWidget(removeButton);
    mainLayout->addLayout(buttonLayout);

    // Filter section
    QHBoxLayout* filterLayout = new QHBoxLayout;
    filterTypeBox = new QComboBox; filterTypeBox->setEditable(true); filterLayout->addWidget(new QLabel("Type")); filterLayout->addWidget(filterTypeBox);
    filterQtyMin = new QSpinBox; filterQtyMin->setRange(0, 1000); filterLayout->addWidget(new QLabel("Min Qty")); filterLayout->addWidget(filterQtyMin);
    filterMaxPrice = new QDoubleSpinBox; filterMaxPrice->setRange(0, 10000); filterMaxPrice->setDecimals(2); filterLayout->addWidget(new QLabel("Max Price")); filterLayout->addWidget(filterMaxPrice);
    filterButton = new QPushButton("Apply Filter"); filterLayout->addWidget(filterButton);
    mainLayout->addLayout(filterLayout);

    setCentralWidget(central);
}

void MainWindow::connectSignals()
{
    connect(addButton, &QPushButton::clicked, this, [this]() {
        controller.addItem(getInputItem());
        refreshTable(controller.getAllItems());
    });

    connect(updateButton, &QPushButton::clicked, this, [this]() {
        controller.updateItem(getInputItem());
        refreshTable(controller.getAllItems());
    });

    connect(removeButton, &QPushButton::clicked, this, [this]() {
        controller.removeItem(nameInput->text());
        refreshTable(controller.getAllItems());
    });

    connect(filterButton, &QPushButton::clicked, this, [this]() {
        auto andFilter = std::make_shared<FilterAND>();
        QString type = filterTypeBox->currentText();
        if (!type.isEmpty()) andFilter->addFilter(std::make_shared<FilterByType>(type));
        if (filterQtyMin->value() > 0) andFilter->addFilter(std::make_shared<FilterByMinQuantity>(filterQtyMin->value()));
        if (filterMaxPrice->value() < 10000) andFilter->addFilter(std::make_shared<FilterByMaxPrice>(filterMaxPrice->value()));
        refreshTable(controller.filterItems(andFilter));
    });

    // Undo (Ctrl + Z)
    QShortcut* undoShortcut = new QShortcut(QKeySequence("Ctrl+Z"), this);
    connect(undoShortcut, &QShortcut::activated, [this]() {
        if (!controller.undo()) QMessageBox::information(this, "Undo", "Nothing to undo.");
        refreshTable(controller.getAllItems());
    });

    // Redo (Ctrl + Y)
    QShortcut* redoShortcut = new QShortcut(QKeySequence("Ctrl+Y"), this);
    connect(redoShortcut, &QShortcut::activated, [this]() {
        if (!controller.redo()) QMessageBox::information(this, "Redo", "Nothing to redo.");
        refreshTable(controller.getAllItems());
    });
}

Item MainWindow::getInputItem() const
{
    return Item(
        nameInput->text(),
        typeInput->text(),
        quantityInput->value(),
        priceInput->value()
        );
}

void MainWindow::refreshTable(const std::vector<Item>& items)
{
    table->setRowCount(static_cast<int>(items.size()));
    int row = 0;
    for (const auto& item : items) {
        table->setItem(row, 0, new QTableWidgetItem(item.getName()));
        table->setItem(row, 1, new QTableWidgetItem(item.getType()));
        table->setItem(row, 2, new QTableWidgetItem(QString::number(item.getQuantity())));
        table->setItem(row, 3, new QTableWidgetItem(QString::number(item.getPrice())));
        row++;
    }
}
