#include "jsonrepository.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

JSONRepository::JSONRepository(const QString& filename) : filename(filename) {
    loadFromFile();
}

void JSONRepository::loadFromFile() {
    items.clear();

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonArray array = doc.array();

    for (const QJsonValue& val : array) {
        QJsonObject obj = val.toObject();
        items.emplace_back(
            obj["name"].toString(),
            obj["type"].toString(),
            obj["quantity"].toInt(),
            obj["price"].toDouble()
            );
    }
}

void JSONRepository::saveToFile() const {
    QJsonArray array;
    for (const Item& item : items) {
        QJsonObject obj;
        obj["name"] = item.getName();
        obj["type"] = item.getType();
        obj["quantity"] = item.getQuantity();
        obj["price"] = item.getPrice();
        array.append(obj);
    }

    QJsonDocument doc(array);
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(doc.toJson());
        file.close();
    }
}

void JSONRepository::addItem(const Item& item) {
    items.push_back(item);
    saveToFile();
}

void JSONRepository::removeItem(const QString& name) {
    items.erase(std::remove_if(items.begin(), items.end(),
                               [&](const Item& i) { return i.getName() == name; }), items.end());
    saveToFile();
}

void JSONRepository::updateItem(const Item& item) {
    for (auto& i : items) {
        if (i.getName() == item.getName()) {
            i = item;
            break;
        }
    }
    saveToFile();
}

std::vector<Item> JSONRepository::getAllItems() const {
    return items;
}
