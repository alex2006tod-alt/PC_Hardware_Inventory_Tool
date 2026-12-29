#ifndef JSONREPOSITORY_H
#define JSONREPOSITORY_H

#include "repository/repository.h"
#include <QString>
#include <vector>

class JSONRepository : public Repository {
private:
    QString filename;
    std::vector<Item> items;

    void loadFromFile();
    void saveToFile() const;

public:
    explicit JSONRepository(const QString& filename);

    void addItem(const Item& item) override;
    void removeItem(const QString& name) override;
    void updateItem(const Item& item) override;
    std::vector<Item> getAllItems() const override;
};

#endif // JSONREPOSITORY_H
