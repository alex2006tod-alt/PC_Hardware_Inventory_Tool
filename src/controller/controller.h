#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "controller/command.h"
#include "controller/filterstrategy.h"
#include "repository/repository.h"

#include <QString>
#include <memory>
#include <stack>
#include <vector>

class Controller {
private:
    Repository* repo;
    std::stack<std::unique_ptr<Command>> undoStack;
    std::stack<std::unique_ptr<Command>> redoStack;

    void clearRedoStack();

public:
    explicit Controller(Repository& repo);

    void setRepository(Repository& newRepo);

    bool addItem(const Item& item);
    bool removeItem(const QString& name);
    bool updateItem(const Item& item);

    std::vector<Item> getAllItems() const;
    std::vector<QString> getDistinctTypes() const;

    bool undo();
    bool redo();
    bool canUndo() const;
    bool canRedo() const;

    std::vector<Item> filterItems(std::shared_ptr<FilterStrategy> strategy) const;
};

#endif // CONTROLLER_H
