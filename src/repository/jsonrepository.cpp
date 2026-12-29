#include "repository/jsonrepository.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

JSONRepository::JSONRepository(const QString& filename) : filename(filename) {
    loadFromFile();
}

void JSONRepository::loadFromFile() {
    items.clear();

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    const QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
        return;
    }

    const QJsonArray array = doc.array();
    for (const QJsonValue& val : array) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject obj = val.toObject();
        const QJsonValue nameVal = obj.value(QStringLiteral("name"));
        if (!nameVal.isString()) {
            continue;
        }
        const QString name = nameVal.toString();
        if (name.trimmed().isEmpty()) {
            continue;
        }

        const int quantity = obj.value(QStringLiteral("quantity")).toInt(-1);
        const double price = obj.value(QStringLiteral("price")).toDouble(-1.0);
        if (quantity < 0 || price < 0.0) {
            continue;
        }

        items.emplace_back(
            name,
            obj.value(QStringLiteral("type")).toString(),
            quantity,
            price
        );
    }
}

void JSONRepository::saveToFile() const {
    QJsonArray array;
    for (const Item& item : items) {
        QJsonObject obj;
        obj[QStringLiteral("name")] = item.getName();
        obj[QStringLiteral("type")] = item.getType();
        obj[QStringLiteral("quantity")] = item.getQuantity();
        obj[QStringLiteral("price")] = item.getPrice();
        array.append(obj);
    }

    const QJsonDocument doc(array);
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(doc.toJson());
    }
}

void JSONRepository::addItem(const Item& item) {
    items.push_back(item);
    saveToFile();
}

void JSONRepository::removeItem(const QString& name) {
    auto newEnd = std::remove_if(items.begin(), items.end(),
                                 [&name](const Item& i) { return i.getName() == name; });
    if (newEnd != items.end()) {
        items.erase(newEnd, items.end());
        saveToFile();
    }
}

void JSONRepository::updateItem(const Item& item) {
    for (auto& existing : items) {
        if (existing.getName() == item.getName()) {
            existing = item;
            saveToFile();
            return;
        }
    }
}

std::vector<Item> JSONRepository::getAllItems() const {
    return items;
}
