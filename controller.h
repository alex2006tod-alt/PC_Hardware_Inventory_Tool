#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "repository.h"
#include "command.h"
#include "filterstrategy.h"

#include <stack>
#include <memory>

class Controller {
private:
    Repository& repo;
    std::stack<std::unique_ptr<Command>> undoStack;
    std::stack<std::unique_ptr<Command>> redoStack;

public:
    Controller(Repository& repo);

    void addItem(const Item& item);
    void removeItem(const QString& name);
    void updateItem(const Item& item);

    std::vector<Item> getAllItems() const;

    bool undo();
    bool redo();

    std::vector<Item> filterItems(std::shared_ptr<FilterStrategy> strategy) const;
};

#endif // CONTROLLER_H
