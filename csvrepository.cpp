#include "csvrepository.h"
#include <QFile>
#include <QTextStream>

CSVRepository::CSVRepository(const QString& filename) : filename(filename) {
    loadFromFile();
}

void CSVRepository::loadFromFile() {
    items.clear();
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&file);

    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(",");
        if (parts.size() == 4) {
            items.emplace_back(parts[0], parts[1], parts[2].toInt(), parts[3].toDouble());
        }
    }
    file.close();
}

void CSVRepository::saveToFile() const {
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);

    for (const auto& item : items) {
        out << item.getName() << "," << item.getType() << "," << item.getQuantity() << "," << item.getPrice() << "\n";
    }
    file.close();
}

void CSVRepository::addItem(const Item& item) {
    items.push_back(item);
    saveToFile();
}

void CSVRepository::removeItem(const QString& name) {
    items.erase(std::remove_if(items.begin(), items.end(),
                               [&name](const Item& i) { return i.getName() == name; }), items.end());
    saveToFile();
}

void CSVRepository::updateItem(const Item& item) {
    for (auto& i : items) {
        if (i.getName() == item.getName()) {
            i = item;
            break;
        }
    }
    saveToFile();
}

std::vector<Item> CSVRepository::getAllItems() const {
    return items;
}
