#include "controller.h"

Controller::Controller(Repository& r) : repo(r) {}

void Controller::addItem(const Item& item) {
    auto cmd = std::make_unique<AddCommand>(repo, item);
    cmd->execute();
    undoStack.push(std::move(cmd));
    while (!redoStack.empty()) redoStack.pop();
}

void Controller::removeItem(const QString& name) {
    auto items = repo.getAllItems();
    auto it = std::find_if(items.begin(), items.end(), [&](const Item& i) { return i.getName() == name; });
    if (it != items.end()) {
        auto cmd = std::make_unique<RemoveCommand>(repo, *it);
        cmd->execute();
        undoStack.push(std::move(cmd));
        while (!redoStack.empty()) redoStack.pop();
    }
}

void Controller::updateItem(const Item& newItem) {
    auto items = repo.getAllItems();
    auto it = std::find_if(items.begin(), items.end(), [&](const Item& i) { return i.getName() == newItem.getName(); });
    if (it != items.end()) {
        auto cmd = std::make_unique<UpdateCommand>(repo, *it, newItem);
        cmd->execute();
        undoStack.push(std::move(cmd));
        while (!redoStack.empty()) redoStack.pop();
    }
}

std::vector<Item> Controller::getAllItems() const {
    return repo.getAllItems();
}

bool Controller::undo() {
    if (undoStack.empty()) return false;
    auto cmd = std::move(undoStack.top());
    undoStack.pop();
    cmd->undo();
    redoStack.push(std::move(cmd));
    return true;
}

bool Controller::redo() {
    if (redoStack.empty()) return false;
    auto cmd = std::move(redoStack.top());
    redoStack.pop();
    cmd->execute();
    undoStack.push(std::move(cmd));
    return true;
}

std::vector<Item> Controller::filterItems(std::shared_ptr<FilterStrategy> strategy) const {
    return strategy->filter(repo.getAllItems());
}
