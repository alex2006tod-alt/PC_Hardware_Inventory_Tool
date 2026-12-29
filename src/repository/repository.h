#ifndef REPOSITORY_H
#define REPOSITORY_H

#include "model/item.h"
#include <vector>

class Repository {
public:
    virtual ~Repository() = default;

    virtual void addItem(const Item& item) = 0;
    virtual void removeItem(const QString& name) = 0;
    virtual void updateItem(const Item& item) = 0;
    virtual std::vector<Item> getAllItems() const = 0;
};

#endif // REPOSITORY_H
