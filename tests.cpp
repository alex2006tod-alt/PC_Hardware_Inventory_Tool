#include <QtTest>
#include "item.h"
#include "csvrepository.h"
#include "jsonrepository.h"
#include "controller.h"
#include "filterstrategy.h"

class InventoryTests : public QObject {
    Q_OBJECT

private slots:
    void testItem();
    void testCSVRepo();
    void testJSONRepo();
    void testControllerUndoRedo();
    void testFiltering();
};

// ---------- ITEM ----------
void InventoryTests::testItem() {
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
    CSVRepository repo("test_inventory.csv");
    repo.removeItem("TEST");

    Item testItem("TEST", "Dummy", 3, 111.11);
    repo.addItem(testItem);
    auto items = repo.getAllItems();
    QVERIFY(std::any_of(items.begin(), items.end(), [](const Item& i) { return i.getName() == "TEST"; }));

    testItem.setQuantity(10);
    repo.updateItem(testItem);
    items = repo.getAllItems();
    for (const Item& i : items) {
        if (i.getName() == "TEST")
            QCOMPARE(i.getQuantity(), 10);
    }

    repo.removeItem("TEST");
    items = repo.getAllItems();
    QVERIFY(std::none_of(items.begin(), items.end(), [](const Item& i) { return i.getName() == "TEST"; }));
}

// ---------- JSON ----------
void InventoryTests::testJSONRepo() {
    JSONRepository repo("test_inventory.json");
    repo.removeItem("TEST");

    Item testItem("TEST", "Dummy", 3, 222.22);
    repo.addItem(testItem);
    auto items = repo.getAllItems();
    QVERIFY(std::any_of(items.begin(), items.end(), [](const Item& i) { return i.getName() == "TEST"; }));

    testItem.setQuantity(7);
    repo.updateItem(testItem);
    items = repo.getAllItems();
    for (const Item& i : items) {
        if (i.getName() == "TEST")
            QCOMPARE(i.getQuantity(), 7);
    }

    repo.removeItem("TEST");
    items = repo.getAllItems();
    QVERIFY(std::none_of(items.begin(), items.end(), [](const Item& i) { return i.getName() == "TEST"; }));
}

// ---------- CONTROLLER ----------
void InventoryTests::testControllerUndoRedo() {
    JSONRepository repo("test_controller.json");
    Controller ctrl(repo);
    ctrl.removeItem("TEST");

    Item item("TEST", "Processor", 2, 100.0);
    ctrl.addItem(item);
    QCOMPARE(ctrl.getAllItems().size(), 1);

    ctrl.undo(); // Should remove
    QCOMPARE(ctrl.getAllItems().size(), 0);

    ctrl.redo(); // Should add again
    QCOMPARE(ctrl.getAllItems().size(), 1);

    ctrl.updateItem(Item("TEST", "Processor", 4, 200.0));
    auto items = ctrl.getAllItems();
    QCOMPARE(items[0].getQuantity(), 4);

    ctrl.undo(); // Back to 2
    items = ctrl.getAllItems();
    QCOMPARE(items[0].getQuantity(), 2);
}

// ---------- FILTERING ----------
void InventoryTests::testFiltering() {
    std::vector<Item> items = {
        Item("A", "RAM", 4, 75),
        Item("B", "CPU", 10, 250),
        Item("C", "RAM", 12, 80),
        Item("D", "SSD", 5, 95)
    };

    auto filter = std::make_shared<FilterAND>();
    filter->addFilter(std::make_shared<FilterByType>("RAM"));
    filter->addFilter(std::make_shared<FilterByMinQuantity>(10));

    auto result = filter->filter(items);
    QCOMPARE(result.size(), 1);
    QCOMPARE(result[0].getName(), QString("C"));

    auto orFilter = std::make_shared<FilterOR>();
    orFilter->addFilter(std::make_shared<FilterByType>("SSD"));
    orFilter->addFilter(std::make_shared<FilterByMaxPrice>(80));

    result = orFilter->filter(items);
    QCOMPARE(result.size(), 3); // A, C, D
}

QTEST_MAIN(InventoryTests)
#include "tests.moc"
