#include "ui/mainwindow.h"
#include "controller/filterstrategy.h"
#include "repository/csvrepository.h"
#include "repository/jsonrepository.h"

#include <QAbstractItemView>
#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIODevice>
#include <QKeySequence>
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTableWidgetItem>
#include <QTableWidgetSelectionRange>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <memory>
#include <utility>

namespace {

constexpr int kMaxQuantity = 10000;
constexpr double kMaxPrice = 10000.0;
constexpr double kPriceEpsilon = 1e-6;
constexpr int kStatusMessageTimeoutMs = 3500;

class NumericTableWidgetItem final : public QTableWidgetItem
{
public:
    using QTableWidgetItem::QTableWidgetItem;

    bool operator<(const QTableWidgetItem& other) const override
    {
        return data(Qt::UserRole).toDouble() < other.data(Qt::UserRole).toDouble();
    }
};

bool isCsvPath(const QString& filePath)
{
    return filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive);
}

QString formatStorageDescription(const QString& filePath, bool asCsv)
{
    return QStringLiteral("%1: %2").arg(
        asCsv ? QStringLiteral("CSV") : QStringLiteral("JSON"),
        QDir::toNativeSeparators(filePath));
}

} // namespace

MainWindow::MainWindow(Controller& ctrl, const QString& storageDescription, QWidget* parent)
    : QMainWindow(parent), controller(ctrl)
{
    setWindowTitle(QStringLiteral("PC Hardware Inventory Manager"));
    resize(900, 560);

    setupMenuBar();
    setupUI();
    setupStatusBar(storageDescription);
    connectSignals();
    refreshInventoryView();
}

void MainWindow::setupMenuBar()
{
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("&File"));

    QAction* openAction = fileMenu->addAction(QStringLiteral("&Open / Switch Storage (JSON/CSV)..."));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openStorageFile);

    QAction* newAction = fileMenu->addAction(QStringLiteral("&New Storage File (JSON/CSV)..."));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::createStorageFile);

    fileMenu->addSeparator();

    QAction* exportCsvAction = fileMenu->addAction(QStringLiteral("Export to &CSV..."));
    connect(exportCsvAction, &QAction::triggered, this, [this]() {
        exportInventory(true);
    });

    QAction* exportJsonAction = fileMenu->addAction(QStringLiteral("Export to &JSON..."));
    connect(exportJsonAction, &QAction::triggered, this, [this]() {
        exportInventory(false);
    });

    fileMenu->addSeparator();

    QAction* exitAction = fileMenu->addAction(QStringLiteral("E&xit"));
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
}

void MainWindow::setupUI()
{
    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    // Table
    table = new QTableWidget(central);
    table->setColumnCount(4);
    table->setHorizontalHeaderLabels({
        QStringLiteral("Name"),
        QStringLiteral("Type"),
        QStringLiteral("Quantity"),
        QStringLiteral("Price")
    });
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    // Input fields
    auto* formLayout = new QHBoxLayout;
    nameInput = new QLineEdit(central);
    nameInput->setPlaceholderText(QStringLiteral("Component name"));

    typeInput = new QLineEdit(central);
    typeInput->setPlaceholderText(QStringLiteral("Hardware type"));

    quantityInput = new QSpinBox(central);
    quantityInput->setRange(0, kMaxQuantity);

    priceInput = new QDoubleSpinBox(central);
    priceInput->setRange(0.0, kMaxPrice);
    priceInput->setDecimals(2);
    priceInput->setPrefix(QStringLiteral("$"));

    formLayout->addWidget(new QLabel(QStringLiteral("Name"), central));
    formLayout->addWidget(nameInput, 2);
    formLayout->addWidget(new QLabel(QStringLiteral("Type"), central));
    formLayout->addWidget(typeInput, 1);
    formLayout->addWidget(new QLabel(QStringLiteral("Quantity"), central));
    formLayout->addWidget(quantityInput);
    formLayout->addWidget(new QLabel(QStringLiteral("Price"), central));
    formLayout->addWidget(priceInput);
    mainLayout->addLayout(formLayout);

    // Action buttons
    auto* buttonLayout = new QHBoxLayout;
    addButton = new QPushButton(QStringLiteral("Add"), central);
    updateButton = new QPushButton(QStringLiteral("Update"), central);
    removeButton = new QPushButton(QStringLiteral("Remove"), central);

    undoButton = new QPushButton(QStringLiteral("Undo"), central);
    undoButton->setToolTip(QStringLiteral("Undo (Ctrl+Z)"));

    redoButton = new QPushButton(QStringLiteral("Redo"), central);
    redoButton->setToolTip(QStringLiteral("Redo (Ctrl+Y)"));

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(updateButton);
    buttonLayout->addWidget(removeButton);
    buttonLayout->addSpacing(16);
    buttonLayout->addWidget(undoButton);
    buttonLayout->addWidget(redoButton);
    mainLayout->addLayout(buttonLayout);

    // Filter section
    auto* filterLayout = new QHBoxLayout;
    filterTypeBox = new QComboBox(central);
    filterTypeBox->setEditable(true);
    filterTypeBox->setInsertPolicy(QComboBox::NoInsert);
    filterTypeBox->setMinimumWidth(130);

    filterQtyMin = new QSpinBox(central);
    filterQtyMin->setRange(0, kMaxQuantity);

    filterMaxPrice = new QDoubleSpinBox(central);
    filterMaxPrice->setRange(0.0, kMaxPrice);
    filterMaxPrice->setDecimals(2);
    filterMaxPrice->setPrefix(QStringLiteral("$"));
    filterMaxPrice->setValue(kMaxPrice);

    filterModeBox = new QComboBox(central);
    filterModeBox->addItems({QStringLiteral("AND"), QStringLiteral("OR")});

    filterButton = new QPushButton(QStringLiteral("Apply Filter"), central);
    clearFilterButton = new QPushButton(QStringLiteral("Clear Filter"), central);

    filterLayout->addWidget(new QLabel(QStringLiteral("Type"), central));
    filterLayout->addWidget(filterTypeBox, 1);
    filterLayout->addWidget(new QLabel(QStringLiteral("Min Qty"), central));
    filterLayout->addWidget(filterQtyMin);
    filterLayout->addWidget(new QLabel(QStringLiteral("Max Price"), central));
    filterLayout->addWidget(filterMaxPrice);
    filterLayout->addWidget(new QLabel(QStringLiteral("Mode"), central));
    filterLayout->addWidget(filterModeBox);
    filterLayout->addWidget(filterButton);
    filterLayout->addWidget(clearFilterButton);
    mainLayout->addLayout(filterLayout);

    setCentralWidget(central);
}

void MainWindow::setupStatusBar(const QString& storageDescription)
{
    storageStatusLabel = new QLabel(this);
    statusBar()->addPermanentWidget(storageStatusLabel);
    updateStorageStatus(storageDescription);
}

void MainWindow::connectSignals()
{
    connect(table, &QTableWidget::itemSelectionChanged, this, [this]() {
        const QList<QTableWidgetSelectionRange> ranges = table->selectedRanges();
        if (!ranges.isEmpty()) {
            populateInputsFromRow(ranges.first().topRow());
        }
    });

    connect(table, &QTableWidget::cellClicked, this, [this](int row, int) {
        populateInputsFromRow(row);
    });

    connect(addButton, &QPushButton::clicked, this, [this]() {
        const Item item = getInputItem();
        if (item.getName().isEmpty() || item.getType().isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Invalid Input"),
                                 QStringLiteral("Name and Type cannot be empty."));
            return;
        }
        if (!controller.addItem(item)) {
            QMessageBox::warning(this, QStringLiteral("Duplicate Item"),
                                 QStringLiteral("An item named \"%1\" already exists.").arg(item.getName()));
            return;
        }
        refreshInventoryView();
        statusBar()->showMessage(QStringLiteral("Added \"%1\".").arg(item.getName()), kStatusMessageTimeoutMs);
    });

    connect(updateButton, &QPushButton::clicked, this, [this]() {
        const Item item = getInputItem();
        if (item.getName().isEmpty() || item.getType().isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Invalid Input"),
                                 QStringLiteral("Name and Type cannot be empty."));
            return;
        }
        if (!controller.updateItem(item)) {
            QMessageBox::warning(this, QStringLiteral("Item Not Found"),
                                 QStringLiteral("No item found with the name \"%1\".").arg(item.getName()));
            return;
        }
        refreshInventoryView();
        statusBar()->showMessage(QStringLiteral("Updated \"%1\".").arg(item.getName()), kStatusMessageTimeoutMs);
    });

    connect(removeButton, &QPushButton::clicked, this, [this]() {
        const QString name = nameInput->text().trimmed();
        if (name.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Invalid Input"),
                                 QStringLiteral("Please enter or select the name of the item to remove."));
            return;
        }
        if (!controller.removeItem(name)) {
            QMessageBox::warning(this, QStringLiteral("Item Not Found"),
                                 QStringLiteral("No item found with the name \"%1\".").arg(name));
            return;
        }
        refreshInventoryView();
        statusBar()->showMessage(QStringLiteral("Removed \"%1\".").arg(name), kStatusMessageTimeoutMs);
    });

    connect(undoButton, &QPushButton::clicked, this, &MainWindow::performUndo);
    connect(redoButton, &QPushButton::clicked, this, &MainWindow::performRedo);

    auto* undoShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Z")), this);
    connect(undoShortcut, &QShortcut::activated, this, &MainWindow::performUndo);

    auto* redoShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Y")), this);
    connect(redoShortcut, &QShortcut::activated, this, &MainWindow::performRedo);

    connect(filterButton, &QPushButton::clicked, this, &MainWindow::applyFilters);
    connect(clearFilterButton, &QPushButton::clicked, this, &MainWindow::clearFilters);
}

Item MainWindow::getInputItem() const
{
    return Item(
        nameInput->text().trimmed(),
        typeInput->text().trimmed(),
        quantityInput->value(),
        priceInput->value()
    );
}

void MainWindow::refreshTable(const std::vector<Item>& items)
{
    table->setSortingEnabled(false);
    table->clearContents();
    table->setRowCount(static_cast<int>(items.size()));

    int row = 0;
    for (const auto& item : items) {
        auto* nameItem = new QTableWidgetItem(item.getName());
        auto* typeItem = new QTableWidgetItem(item.getType());

        auto* qtyItem = new NumericTableWidgetItem(QString::number(item.getQuantity()));
        qtyItem->setData(Qt::UserRole, item.getQuantity());
        qtyItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto* priceItem = new NumericTableWidgetItem(
            QStringLiteral("$") + QString::number(item.getPrice(), 'f', 2));
        priceItem->setData(Qt::UserRole, item.getPrice());
        priceItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        table->setItem(row, 0, nameItem);
        table->setItem(row, 1, typeItem);
        table->setItem(row, 2, qtyItem);
        table->setItem(row, 3, priceItem);
        ++row;
    }

    table->setSortingEnabled(true);
}

void MainWindow::refreshInventoryView()
{
    refreshTable(controller.getAllItems());
    updateFilterTypes();
    updateUndoRedoState();
}

void MainWindow::populateInputsFromRow(int row)
{
    if (row < 0 || row >= table->rowCount()) {
        return;
    }

    const QTableWidgetItem* nameItem = table->item(row, 0);
    const QTableWidgetItem* typeItem = table->item(row, 1);
    const QTableWidgetItem* qtyItem = table->item(row, 2);
    const QTableWidgetItem* priceItem = table->item(row, 3);
    if (!nameItem || !typeItem || !qtyItem || !priceItem) {
        return;
    }

    nameInput->setText(nameItem->text());
    typeInput->setText(typeItem->text());
    quantityInput->setValue(qtyItem->data(Qt::UserRole).toInt());
    priceInput->setValue(priceItem->data(Qt::UserRole).toDouble());
}

void MainWindow::updateFilterTypes()
{
    const QString currentText = filterTypeBox->currentText();
    const QSignalBlocker blocker(filterTypeBox);

    filterTypeBox->clear();
    filterTypeBox->addItem(QString());
    for (const QString& type : controller.getDistinctTypes()) {
        filterTypeBox->addItem(type);
    }

    const int existingIndex = filterTypeBox->findText(currentText);
    if (existingIndex >= 0) {
        filterTypeBox->setCurrentIndex(existingIndex);
    } else {
        filterTypeBox->setEditText(currentText);
    }
}

void MainWindow::updateUndoRedoState()
{
    undoButton->setEnabled(controller.canUndo());
    redoButton->setEnabled(controller.canRedo());
}

void MainWindow::updateStorageStatus(const QString& description)
{
    if (!storageStatusLabel) {
        return;
    }
    const QString text = description.isEmpty()
        ? QStringLiteral("Storage: Active")
        : description;
    storageStatusLabel->setText(text);
    storageStatusLabel->setToolTip(text);
}

void MainWindow::performUndo()
{
    if (!controller.undo()) {
        updateUndoRedoState();
        statusBar()->showMessage(QStringLiteral("Nothing to undo."), kStatusMessageTimeoutMs);
        return;
    }
    refreshInventoryView();
    statusBar()->showMessage(QStringLiteral("Undid last action."), kStatusMessageTimeoutMs);
}

void MainWindow::performRedo()
{
    if (!controller.redo()) {
        updateUndoRedoState();
        statusBar()->showMessage(QStringLiteral("Nothing to redo."), kStatusMessageTimeoutMs);
        return;
    }
    refreshInventoryView();
    statusBar()->showMessage(QStringLiteral("Redid action."), kStatusMessageTimeoutMs);
}

void MainWindow::applyFilters()
{
    const QString type = filterTypeBox->currentText().trimmed();
    const int minQty = filterQtyMin->value();
    const double maxPrice = filterMaxPrice->value();

    const bool hasType = !type.isEmpty();
    const bool hasMinQty = minQty > 0;
    const bool hasMaxPrice = maxPrice < (kMaxPrice - kPriceEpsilon);

    if (!hasType && !hasMinQty && !hasMaxPrice) {
        const auto allItems = controller.getAllItems();
        refreshTable(allItems);
        statusBar()->showMessage(
            QStringLiteral("Showing all %1 item(s).").arg(static_cast<qsizetype>(allItems.size())),
            kStatusMessageTimeoutMs);
        return;
    }

    const bool useOrMode = (filterModeBox->currentText() == QStringLiteral("OR"));
    std::vector<Item> filtered;

    if (useOrMode) {
        auto orFilter = std::make_shared<FilterOR>();
        if (hasType) {
            orFilter->addFilter(std::make_shared<FilterByType>(type));
        }
        if (hasMinQty) {
            orFilter->addFilter(std::make_shared<FilterByMinQuantity>(minQty));
        }
        if (hasMaxPrice) {
            orFilter->addFilter(std::make_shared<FilterByMaxPrice>(maxPrice));
        }
        filtered = controller.filterItems(orFilter);
    } else {
        auto andFilter = std::make_shared<FilterAND>();
        if (hasType) {
            andFilter->addFilter(std::make_shared<FilterByType>(type));
        }
        if (hasMinQty) {
            andFilter->addFilter(std::make_shared<FilterByMinQuantity>(minQty));
        }
        if (hasMaxPrice) {
            andFilter->addFilter(std::make_shared<FilterByMaxPrice>(maxPrice));
        }
        filtered = controller.filterItems(andFilter);
    }

    refreshTable(filtered);
    statusBar()->showMessage(
        QStringLiteral("Filter matched %1 item(s).").arg(static_cast<qsizetype>(filtered.size())),
        kStatusMessageTimeoutMs);
}

void MainWindow::clearFilters()
{
    filterTypeBox->setCurrentIndex(0);
    filterTypeBox->setEditText(QString());
    filterQtyMin->setValue(0);
    filterMaxPrice->setValue(kMaxPrice);
    filterModeBox->setCurrentText(QStringLiteral("AND"));

    refreshTable(controller.getAllItems());
    statusBar()->showMessage(QStringLiteral("Filters cleared."), kStatusMessageTimeoutMs);
}

void MainWindow::openStorageFile()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Open / Switch Storage"),
        QString(),
        QStringLiteral("Inventory Files (*.json *.csv);;JSON Files (*.json);;CSV Files (*.csv)"));

    if (filePath.isEmpty()) {
        return;
    }

    const bool csv = isCsvPath(filePath);
    std::unique_ptr<Repository> nextRepo;
    if (csv) {
        nextRepo = std::make_unique<CSVRepository>(filePath);
    } else {
        nextRepo = std::make_unique<JSONRepository>(filePath);
    }

    const QString description = formatStorageDescription(filePath, csv);
    switchRepository(std::move(nextRepo), description);
    statusBar()->showMessage(QStringLiteral("Loaded %1").arg(description), kStatusMessageTimeoutMs);
}

void MainWindow::createStorageFile()
{
    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("New Storage File"),
        QStringLiteral("inventory.json"),
        QStringLiteral("JSON Files (*.json);;CSV Files (*.csv)"),
        &selectedFilter);

    if (filePath.isEmpty()) {
        return;
    }

    if (!filePath.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive)
        && !filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) {
        if (selectedFilter.contains(QStringLiteral("CSV"), Qt::CaseInsensitive)) {
            filePath += QStringLiteral(".csv");
        } else {
            filePath += QStringLiteral(".json");
        }
    }

    const bool csv = isCsvPath(filePath);

    if (QFileInfo::exists(filePath) && !QFile::remove(filePath)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Cannot Overwrite File"),
            QStringLiteral("Failed to overwrite existing file:\n%1").arg(QDir::toNativeSeparators(filePath)));
        return;
    }

    QFile newFile(filePath);
    if (!newFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Cannot Create File"),
            QStringLiteral("Unable to create storage file:\n%1").arg(QDir::toNativeSeparators(filePath)));
        return;
    }
    if (!csv) {
        newFile.write("[]\n");
    }
    newFile.close();

    std::unique_ptr<Repository> nextRepo;
    if (csv) {
        nextRepo = std::make_unique<CSVRepository>(filePath);
    } else {
        nextRepo = std::make_unique<JSONRepository>(filePath);
    }

    const QString description = formatStorageDescription(filePath, csv);
    switchRepository(std::move(nextRepo), description);
    statusBar()->showMessage(QStringLiteral("Created %1").arg(description), kStatusMessageTimeoutMs);
}

void MainWindow::exportInventory(bool asCsv)
{
    const QString dialogTitle = asCsv
        ? QStringLiteral("Export Inventory to CSV")
        : QStringLiteral("Export Inventory to JSON");
    const QString defaultName = asCsv
        ? QStringLiteral("inventory_export.csv")
        : QStringLiteral("inventory_export.json");
    const QString filter = asCsv
        ? QStringLiteral("CSV Files (*.csv);;All Files (*)")
        : QStringLiteral("JSON Files (*.json);;All Files (*)");

    QString filePath = QFileDialog::getSaveFileName(this, dialogTitle, defaultName, filter);
    if (filePath.isEmpty()) {
        return;
    }

    if (QFileInfo(filePath).suffix().isEmpty()) {
        filePath += asCsv ? QStringLiteral(".csv") : QStringLiteral(".json");
    }

    if (QFileInfo::exists(filePath) && !QFile::remove(filePath)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Export Failed"),
            QStringLiteral("Could not overwrite existing file:\n%1").arg(QDir::toNativeSeparators(filePath)));
        return;
    }

    const std::vector<Item> items = controller.getAllItems();
    if (items.empty()) {
        QFile emptyFile(filePath);
        if (!emptyFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(
                this,
                QStringLiteral("Export Failed"),
                QStringLiteral("Could not write to file:\n%1").arg(QDir::toNativeSeparators(filePath)));
            return;
        }
        if (!asCsv) {
            emptyFile.write("[]\n");
        }
        emptyFile.close();
    } else {
        if (asCsv) {
            CSVRepository exportRepo(filePath);
            for (const Item& item : items) {
                exportRepo.addItem(item);
            }
        } else {
            JSONRepository exportRepo(filePath);
            for (const Item& item : items) {
                exportRepo.addItem(item);
            }
        }

        if (!QFileInfo::exists(filePath)) {
            QMessageBox::warning(
                this,
                QStringLiteral("Export Failed"),
                QStringLiteral("Could not write to file:\n%1").arg(QDir::toNativeSeparators(filePath)));
            return;
        }
    }

    const QString nativePath = QDir::toNativeSeparators(filePath);
    const auto exportedCount = static_cast<qsizetype>(items.size());
    statusBar()->showMessage(
        QStringLiteral("Exported %1 item(s) to %2").arg(exportedCount).arg(nativePath),
        kStatusMessageTimeoutMs);
    QMessageBox::information(
        this,
        QStringLiteral("Export Complete"),
        QStringLiteral("Exported %1 item(s) to:\n%2").arg(exportedCount).arg(nativePath));
}

void MainWindow::switchRepository(std::unique_ptr<Repository> newRepo, const QString& description)
{
    if (!newRepo) {
        return;
    }

    controller.setRepository(*newRepo);
    ownedRepo = std::move(newRepo);

    filterTypeBox->setCurrentIndex(0);
    filterTypeBox->setEditText(QString());
    filterQtyMin->setValue(0);
    filterMaxPrice->setValue(kMaxPrice);
    filterModeBox->setCurrentText(QStringLiteral("AND"));

    updateStorageStatus(description);
    refreshInventoryView();
}
