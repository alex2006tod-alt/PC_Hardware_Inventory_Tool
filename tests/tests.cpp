#include <QFile>
#include <QTemporaryDir>
#include <QTextStream>
#include <QtTest>
#include <cstddef>
#include <memory>
#include <vector>

#include "controller/controller.h"
#include "controller/filterstrategy.h"
#include "model/item.h"
#include "repository/csvrepository.h"
#include "repository/jsonrepository.h"

class InventoryTests : public QObject {
    Q_OBJECT

private:
    QTemporaryDir tempDir;

private slots:
    void initTestCase();
    void cleanupTestCase();

    void testItem();
    void testCSVRepo();
    void testJSONRepo();
    void testControllerValidationAndUndoRedo();
    void testFiltering();
};

void InventoryTests::initTestCase() {
    QVERIFY(tempDir.isValid());
}

void InventoryTests::cleanupTestCase() {
    if (tempDir.isValid()) {
        QVERIFY(tempDir.remove());
    }
}

// ---------- ITEM ----------
void InventoryTests::testItem() {
    Item def;
    QCOMPARE(def.getName(), QString());
    QCOMPARE(def.getType(), QString());
    QCOMPARE(def.getQuantity(), 0);
    QCOMPARE(def.getPrice(), 0.0);

    Item i("CPU", "Processor", 10, 199.99);
    QCOMPARE(i.getName(), QString("CPU"));
    QCOMPARE(i.getType(), QString("Processor"));
    QCOMPARE(i.getQuantity(), 10);
    QCOMPARE(i.getPrice(), 199.99);

    i.setName("GPU");
    i.setType("Graphics");
    i.setQuantity(5);
    i.setPrice(299.99);

    QCOMPARE(i.getName(), QString("GPU"));
    QCOMPARE(i.getType(), QString("Graphics"));
    QCOMPARE(i.getQuantity(), 5);
    QCOMPARE(i.getPrice(), 299.99);
}

// ---------- CSV ----------
void InventoryTests::testCSVRepo() {
    const QString filePath = tempDir.filePath(QStringLiteral("test_inventory.csv"));

    {
        CSVRepository repo(filePath);
        Item gpu("RTX 4070, \"Super\"", "GPU, Desktop", 3, 599.99);
        Item cpu("Ryzen 7", "CPU", 5, 329.50);
        repo.addItem(gpu);
        repo.addItem(cpu);

        auto items = repo.getAllItems();
        QCOMPARE(items.size(), std::size_t{2});
        QCOMPARE(items[0].getName(), QString("RTX 4070, \"Super\""));

        gpu.setQuantity(10);
        gpu.setPrice(549.99);
        repo.updateItem(gpu);
    }

    // Reload from disk to verify escaping and update persistence
    {
        CSVRepository reloaded(filePath);
        auto items = reloaded.getAllItems();
        QCOMPARE(items.size(), std::size_t{2});
        QCOMPARE(items[0].getName(), QString("RTX 4070, \"Super\""));
        QCOMPARE(items[0].getType(), QString("GPU, Desktop"));
        QCOMPARE(items[0].getQuantity(), 10);
        QCOMPARE(items[0].getPrice(), 549.99);
        QCOMPARE(items[1].getName(), QString("Ryzen 7"));

        reloaded.removeItem("RTX 4070, \"Super\"");
        items = reloaded.getAllItems();
        QCOMPARE(items.size(), std::size_t{1});
    }

    // Reload again to verify removal persisted on disk
    {
        CSVRepository afterRemove(filePath);
        const auto items = afterRemove.getAllItems();
        QCOMPARE(items.size(), std::size_t{1});
        QCOMPARE(items[0].getName(), QString("Ryzen 7"));
    }

    // Malformed CSV lines should be gracefully skipped
    const QString malformedPath = tempDir.filePath(QStringLiteral("malformed.csv"));
    {
        QFile file(malformedPath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << "\n";
        out << "   \n";
        out << "OnlyTwo,Fields\n";
        out << "Too,Many,1,2.0,Extra\n";
        out << "BadQty,CPU,not_an_int,100.0\n";
        out << "BadPrice,CPU,2,not_a_double\n";
        out << "NegQty,CPU,-1,100.0\n";
        out << "NegPrice,CPU,2,-10.0\n";
        out << "   ,CPU,2,100.0\n";
        out << "ValidRAM,RAM,4,89.99\n";
        out << "\"Item, \"\"Quoted\"\"\",SSD,0,0.00\n";
    }

    CSVRepository malformedRepo(malformedPath);
    const auto validItems = malformedRepo.getAllItems();
    QCOMPARE(validItems.size(), std::size_t{2});
    QCOMPARE(validItems[0].getName(), QString("ValidRAM"));
    QCOMPARE(validItems[0].getType(), QString("RAM"));
    QCOMPARE(validItems[0].getQuantity(), 4);
    QCOMPARE(validItems[0].getPrice(), 89.99);
    QCOMPARE(validItems[1].getName(), QString("Item, \"Quoted\""));
    QCOMPARE(validItems[1].getType(), QString("SSD"));
    QCOMPARE(validItems[1].getQuantity(), 0);
    QCOMPARE(validItems[1].getPrice(), 0.0);
}

// ---------- JSON ----------
void InventoryTests::testJSONRepo() {
    const QString filePath = tempDir.filePath(QStringLiteral("test_inventory.json"));

    {
        JSONRepository repo(filePath);
        Item first("RTX 4080", "GPU", 3, 1099.99);
        Item second("SSD 1TB", "SSD", 8, 89.50);
        repo.addItem(first);
        repo.addItem(second);

        auto items = repo.getAllItems();
        QCOMPARE(items.size(), std::size_t{2});

        first.setQuantity(7);
        first.setPrice(999.99);
        repo.updateItem(first);
    }

    // Reload from disk to verify persistence round-trip
    {
        JSONRepository reloaded(filePath);
        auto items = reloaded.getAllItems();
        QCOMPARE(items.size(), std::size_t{2});
        QCOMPARE(items[0].getName(), QString("RTX 4080"));
        QCOMPARE(items[0].getType(), QString("GPU"));
        QCOMPARE(items[0].getQuantity(), 7);
        QCOMPARE(items[0].getPrice(), 999.99);

        reloaded.removeItem("RTX 4080");
        items = reloaded.getAllItems();
        QCOMPARE(items.size(), std::size_t{1});
    }

    // Reload again to verify removal persisted on disk
    {
        JSONRepository afterRemove(filePath);
        const auto items = afterRemove.getAllItems();
        QCOMPARE(items.size(), std::size_t{1});
        QCOMPARE(items[0].getName(), QString("SSD 1TB"));
    }

    // Invalid JSON syntax
    const QString badSyntaxPath = tempDir.filePath(QStringLiteral("bad_syntax.json"));
    {
        QFile file(badSyntaxPath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write("{ invalid json [");
    }
    {
        JSONRepository badSyntaxRepo(badSyntaxPath);
        QCOMPARE(badSyntaxRepo.getAllItems().size(), std::size_t{0});
    }

    // Non-array JSON root
    const QString nonArrayPath = tempDir.filePath(QStringLiteral("non_array.json"));
    {
        QFile file(nonArrayPath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write(R"({"name":"CPU","type":"Processor","quantity":2,"price":100.0})");
    }
    {
        JSONRepository nonArrayRepo(nonArrayPath);
        QCOMPARE(nonArrayRepo.getAllItems().size(), std::size_t{0});
    }

    // Mixed valid and malformed/partial JSON entries
    const QString mixedPath = tempDir.filePath(QStringLiteral("mixed_entries.json"));
    {
        QFile file(mixedPath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write(R"([
            42,
            "not an object",
            null,
            {"type": "CPU", "quantity": 1, "price": 10.0},
            {"name": 123, "type": "CPU", "quantity": 1, "price": 10.0},
            {"name": "   ", "type": "CPU", "quantity": 1, "price": 10.0},
            {"name": "NegQty", "type": "CPU", "quantity": -1, "price": 10.0},
            {"name": "NegPrice", "type": "CPU", "quantity": 1, "price": -0.5},
            {"name": "Partial", "type": "CPU"},
            {"name": "BadNumbers", "type": "CPU", "quantity": "two", "price": "ten"},
            {"name": "GoodItem", "type": "RAM", "quantity": 8, "price": 49.5},
            {"name": "ZeroItem", "type": "Case", "quantity": 0, "price": 0.0}
        ])");
    }
    {
        JSONRepository mixedRepo(mixedPath);
        const auto items = mixedRepo.getAllItems();
        QCOMPARE(items.size(), std::size_t{2});
        QCOMPARE(items[0].getName(), QString("GoodItem"));
        QCOMPARE(items[0].getType(), QString("RAM"));
        QCOMPARE(items[0].getQuantity(), 8);
        QCOMPARE(items[0].getPrice(), 49.5);
        QCOMPARE(items[1].getName(), QString("ZeroItem"));
        QCOMPARE(items[1].getType(), QString("Case"));
        QCOMPARE(items[1].getQuantity(), 0);
        QCOMPARE(items[1].getPrice(), 0.0);
    }
}

// ---------- CONTROLLER ----------
void InventoryTests::testControllerValidationAndUndoRedo() {
    const QString repo1Path = tempDir.filePath(QStringLiteral("test_controller_1.json"));
    const QString repo2Path = tempDir.filePath(QStringLiteral("test_controller_2.csv"));

    JSONRepository repo1(repo1Path);
    Controller ctrl(repo1);

    // Empty stacks initially
    QVERIFY(!ctrl.canUndo());
    QVERIFY(!ctrl.canRedo());
    QVERIFY(!ctrl.undo());
    QVERIFY(!ctrl.redo());

    // Validation rejections on addItem
    QVERIFY(!ctrl.addItem(Item("   ", "CPU", 1, 50.0)));
    QVERIFY(!ctrl.addItem(Item("Ryzen 5", "   ", 1, 50.0)));
    QVERIFY(!ctrl.addItem(Item("Ryzen 5", "CPU", -1, 50.0)));
    QVERIFY(!ctrl.addItem(Item("Ryzen 5", "CPU", 1, -0.01)));
    QVERIFY(!ctrl.canUndo());
    QCOMPARE(ctrl.getAllItems().size(), std::size_t{0});

    // Update/remove non-existent item returns false
    QVERIFY(!ctrl.removeItem("MISSING"));
    QVERIFY(!ctrl.updateItem(Item("MISSING", "CPU", 1, 50.0)));

    // Add item & reject duplicate
    Item item("Ryzen 5", "CPU", 2, 150.0);
    QVERIFY(ctrl.addItem(item));
    QVERIFY(!ctrl.addItem(item));
    QCOMPARE(ctrl.getAllItems().size(), std::size_t{1});
    QVERIFY(ctrl.canUndo());
    QVERIFY(!ctrl.canRedo());

    // Validation rejections on updateItem
    QVERIFY(!ctrl.updateItem(Item("", "CPU", 2, 150.0)));
    QVERIFY(!ctrl.updateItem(Item("Ryzen 5", "   ", 2, 150.0)));
    QVERIFY(!ctrl.updateItem(Item("Ryzen 5", "CPU", -2, 150.0)));
    QVERIFY(!ctrl.updateItem(Item("Ryzen 5", "CPU", 2, -5.0)));

    // Undo/redo add
    QVERIFY(ctrl.undo());
    QCOMPARE(ctrl.getAllItems().size(), std::size_t{0});
    QVERIFY(!ctrl.canUndo());
    QVERIFY(ctrl.canRedo());
    QVERIFY(!ctrl.undo());

    QVERIFY(ctrl.redo());
    QCOMPARE(ctrl.getAllItems().size(), std::size_t{1});
    QVERIFY(ctrl.canUndo());
    QVERIFY(!ctrl.canRedo());
    QVERIFY(!ctrl.redo());

    // Update and undo update
    QVERIFY(ctrl.updateItem(Item("Ryzen 5", "Processor", 4, 200.0)));
    auto items = ctrl.getAllItems();
    QCOMPARE(items[0].getType(), QString("Processor"));
    QCOMPARE(items[0].getQuantity(), 4);
    QCOMPARE(items[0].getPrice(), 200.0);

    QVERIFY(ctrl.undo());
    items = ctrl.getAllItems();
    QCOMPARE(items[0].getType(), QString("CPU"));
    QCOMPARE(items[0].getQuantity(), 2);
    QCOMPARE(items[0].getPrice(), 150.0);
    QVERIFY(ctrl.canRedo());

    // New command clears redo stack
    QVERIFY(ctrl.removeItem("Ryzen 5"));
    QCOMPARE(ctrl.getAllItems().size(), std::size_t{0});
    QVERIFY(!ctrl.canRedo());
    QVERIFY(!ctrl.redo());

    // RemoveCommand undo restores removed item
    QVERIFY(ctrl.undo());
    items = ctrl.getAllItems();
    QCOMPARE(items.size(), std::size_t{1});
    QCOMPARE(items[0].getName(), QString("Ryzen 5"));
    QCOMPARE(items[0].getQuantity(), 2);
    QVERIFY(ctrl.canRedo());

    // getDistinctTypes() returns sorted unique types
    QVERIFY(ctrl.addItem(Item("DDR5 32GB", " RAM ", 4, 120.0)));
    QVERIFY(ctrl.addItem(Item("RTX 4070", "GPU", 2, 599.0)));
    QVERIFY(ctrl.addItem(Item("Core i7", "CPU", 3, 350.0)));
    QVERIFY(ctrl.addItem(Item("NVMe 1TB", "SSD", 5, 90.0)));

    const auto types = ctrl.getDistinctTypes();
    QCOMPARE(types.size(), std::size_t{4});
    QCOMPARE(types[0], QString("CPU"));
    QCOMPARE(types[1], QString("GPU"));
    QCOMPARE(types[2], QString("RAM"));
    QCOMPARE(types[3], QString("SSD"));

    // Put items on both undo and redo stacks before switching repository
    QVERIFY(ctrl.undo());
    QVERIFY(ctrl.canUndo());
    QVERIFY(ctrl.canRedo());

    CSVRepository repo2(repo2Path);
    repo2.addItem(Item("Case X", "Case", 3, 80.0));

    ctrl.setRepository(repo2);
    QVERIFY(!ctrl.canUndo());
    QVERIFY(!ctrl.canRedo());
    QVERIFY(!ctrl.undo());
    QVERIFY(!ctrl.redo());
    QCOMPARE(ctrl.getAllItems().size(), std::size_t{1});
    QCOMPARE(ctrl.getAllItems()[0].getName(), QString("Case X"));

    QVERIFY(ctrl.addItem(Item("PSU 750W", "PSU", 6, 110.0)));
    QCOMPARE(repo2.getAllItems().size(), std::size_t{2});
    QCOMPARE(repo1.getAllItems().size(), std::size_t{4});
}

// ---------- FILTERING ----------
void InventoryTests::testFiltering() {
    const std::vector<Item> items = {
        Item("A", "RAM", 4, 75.0),
        Item("B", "CPU", 10, 250.0),
        Item("C", "RAM", 12, 80.0),
        Item("D", "SSD", 5, 95.0),
        Item("E", "GPU", 2, 500.0)
    };

    // Single strategies
    auto byType = std::make_shared<FilterByType>("RAM");
    auto result = byType->filter(items);
    QCOMPARE(result.size(), std::size_t{2});
    QCOMPARE(result[0].getName(), QString("A"));
    QCOMPARE(result[1].getName(), QString("C"));

    auto byMinQty = std::make_shared<FilterByMinQuantity>(5);
    result = byMinQty->filter(items);
    QCOMPARE(result.size(), std::size_t{3}); // B, C, D

    auto byMaxPrice = std::make_shared<FilterByMaxPrice>(95.0);
    result = byMaxPrice->filter(items);
    QCOMPARE(result.size(), std::size_t{3}); // A, C, D

    // FilterAND
    auto andFilter = std::make_shared<FilterAND>();
    andFilter->addFilter(std::make_shared<FilterByType>("RAM"));
    andFilter->addFilter(std::make_shared<FilterByMinQuantity>(10));

    result = andFilter->filter(items);
    QCOMPARE(result.size(), std::size_t{1});
    QCOMPARE(result[0].getName(), QString("C"));

    // FilterOR
    auto orFilter = std::make_shared<FilterOR>();
    orFilter->addFilter(std::make_shared<FilterByType>("SSD"));
    orFilter->addFilter(std::make_shared<FilterByMaxPrice>(80.0));

    result = orFilter->filter(items);
    QCOMPARE(result.size(), std::size_t{3}); // D, A, C (deduplicated)

    // Nested FilterAND containing FilterOR: (RAM OR CPU) AND minQty >= 10 -> B, C
    auto ramOrCpu = std::make_shared<FilterOR>();
    ramOrCpu->addFilter(std::make_shared<FilterByType>("RAM"));
    ramOrCpu->addFilter(std::make_shared<FilterByType>("CPU"));

    auto nestedAnd = std::make_shared<FilterAND>();
    nestedAnd->addFilter(ramOrCpu);
    nestedAnd->addFilter(std::make_shared<FilterByMinQuantity>(10));

    result = nestedAnd->filter(items);
    QCOMPARE(result.size(), std::size_t{2});
    QCOMPARE(result[0].getName(), QString("C"));
    QCOMPARE(result[1].getName(), QString("B"));

    // Nested FilterOR containing FilterAND: (RAM AND minQty >= 10) OR (GPU AND maxPrice <= 500) -> C, E
    auto gpuUnder500 = std::make_shared<FilterAND>();
    gpuUnder500->addFilter(std::make_shared<FilterByType>("GPU"));
    gpuUnder500->addFilter(std::make_shared<FilterByMaxPrice>(500.0));

    auto nestedOr = std::make_shared<FilterOR>();
    nestedOr->addFilter(andFilter);
    nestedOr->addFilter(gpuUnder500);

    result = nestedOr->filter(items);
    QCOMPARE(result.size(), std::size_t{2});
    QCOMPARE(result[0].getName(), QString("C"));
    QCOMPARE(result[1].getName(), QString("E"));

    // Controller::filterItems(nullptr) returns all items
    JSONRepository repo(tempDir.filePath(QStringLiteral("filter.json")));
    Controller ctrl(repo);
    for (const auto& item : items) {
        QVERIFY(ctrl.addItem(item));
    }
    QCOMPARE(ctrl.filterItems(nullptr).size(), std::size_t{5});
    QCOMPARE(ctrl.filterItems(nestedAnd).size(), std::size_t{2});
}

QTEST_MAIN(InventoryTests)
#include "tests.moc"
