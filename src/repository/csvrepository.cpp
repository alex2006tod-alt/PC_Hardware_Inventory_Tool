#include "repository/csvrepository.h"

#include <QFile>
#include <QStringList>
#include <QTextStream>
#include <algorithm>

namespace {

QString escapeCsvField(const QString& field) {
    if (!field.contains(QLatin1Char(',')) && !field.contains(QLatin1Char('"'))
        && !field.contains(QLatin1Char('\n')) && !field.contains(QLatin1Char('\r'))) {
        return field;
    }
    QString escaped = field;
    escaped.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QStringList parseCsvLine(const QString& line) {
    QStringList fields;
    QString current;
    bool inQuotes = false;

    for (qsizetype i = 0; i < line.size(); ++i) {
        const QChar ch = line.at(i);
        if (inQuotes) {
            if (ch == QLatin1Char('"')) {
                if (i + 1 < line.size() && line.at(i + 1) == QLatin1Char('"')) {
                    current.append(QLatin1Char('"'));
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.append(ch);
            }
        } else {
            if (ch == QLatin1Char('"')) {
                inQuotes = true;
            } else if (ch == QLatin1Char(',')) {
                fields.append(current);
                current.clear();
            } else {
                current.append(ch);
            }
        }
    }
    fields.append(current);
    return fields;
}

} // namespace

CSVRepository::CSVRepository(const QString& filename) : filename(filename) {
    loadFromFile();
}

void CSVRepository::loadFromFile() {
    items.clear();
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.trimmed().isEmpty()) {
            continue;
        }

        const QStringList parts = parseCsvLine(line);
        if (parts.size() != 4) {
            continue;
        }

        bool qtyOk = false;
        bool priceOk = false;
        const int quantity = parts[2].trimmed().toInt(&qtyOk);
        const double price = parts[3].trimmed().toDouble(&priceOk);

        if (!parts[0].trimmed().isEmpty() && qtyOk && priceOk && quantity >= 0 && price >= 0.0) {
            items.emplace_back(parts[0], parts[1], quantity, price);
        }
    }
}

void CSVRepository::saveToFile() const {
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return;
    }

    QTextStream out(&file);
    for (const auto& item : items) {
        out << escapeCsvField(item.getName()) << ','
            << escapeCsvField(item.getType()) << ','
            << item.getQuantity() << ','
            << QString::number(item.getPrice(), 'f', 2) << '\n';
    }
}

void CSVRepository::addItem(const Item& item) {
    items.push_back(item);
    saveToFile();
}

void CSVRepository::removeItem(const QString& name) {
    auto newEnd = std::remove_if(items.begin(), items.end(),
                                 [&name](const Item& i) { return i.getName() == name; });
    if (newEnd != items.end()) {
        items.erase(newEnd, items.end());
        saveToFile();
    }
}

void CSVRepository::updateItem(const Item& item) {
    for (auto& existing : items) {
        if (existing.getName() == item.getName()) {
            existing = item;
            saveToFile();
            return;
        }
    }
}

std::vector<Item> CSVRepository::getAllItems() const {
    return items;
}
