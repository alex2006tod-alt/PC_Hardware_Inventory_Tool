#include "controller/controller.h"

#include <algorithm>
#include <set>
#include <utility>

namespace {

bool isValidItem(const Item& item) {
    return !item.getName().trimmed().isEmpty()
        && !item.getType().trimmed().isEmpty()
        && item.getQuantity() >= 0
        && item.getPrice() >= 0.0;
}

} // namespace

Controller::Controller(Repository& repo) : repo(&repo) {}

void Controller::clearRedoStack() {
    while (!redoStack.empty()) {
        redoStack.pop();
    }
}

void Controller::setRepository(Repository& newRepo) {
    repo = &newRepo;
    while (!undoStack.empty()) {
        undoStack.pop();
    }
    clearRedoStack();
}

bool Controller::addItem(const Item& item) {
    if (!isValidItem(item)) {
        return false;
    }

    const auto items = repo->getAllItems();
    const bool exists = std::any_of(
        items.begin(), items.end(),
        [&item](const Item& existing) { return existing.getName() == item.getName(); });
    if (exists) {
        return false;
    }

    auto cmd = std::make_unique<AddCommand>(*repo, item);
    cmd->execute();
    undoStack.push(std::move(cmd));
    clearRedoStack();
    return true;
}

bool Controller::removeItem(const QString& name) {
    const auto items = repo->getAllItems();
    const auto it = std::find_if(
        items.begin(), items.end(),
        [&name](const Item& existing) { return existing.getName() == name; });
    if (it == items.end()) {
        return false;
    }

    auto cmd = std::make_unique<RemoveCommand>(*repo, *it);
    cmd->execute();
    undoStack.push(std::move(cmd));
    clearRedoStack();
    return true;
}

bool Controller::updateItem(const Item& newItem) {
    if (!isValidItem(newItem)) {
        return false;
    }

    const auto items = repo->getAllItems();
    const auto it = std::find_if(
        items.begin(), items.end(),
        [&newItem](const Item& existing) { return existing.getName() == newItem.getName(); });
    if (it == items.end()) {
        return false;
    }

    auto cmd = std::make_unique<UpdateCommand>(*repo, *it, newItem);
    cmd->execute();
    undoStack.push(std::move(cmd));
    clearRedoStack();
    return true;
}

std::vector<Item> Controller::getAllItems() const {
    return repo->getAllItems();
}

std::vector<QString> Controller::getDistinctTypes() const {
    std::set<QString> uniqueTypes;
    for (const auto& item : repo->getAllItems()) {
        const QString trimmedType = item.getType().trimmed();
        if (!trimmedType.isEmpty()) {
            uniqueTypes.insert(trimmedType);
        }
    }
    return std::vector<QString>(uniqueTypes.begin(), uniqueTypes.end());
}

bool Controller::undo() {
    if (undoStack.empty()) {
        return false;
    }

    auto cmd = std::move(undoStack.top());
    undoStack.pop();
    cmd->undo();
    redoStack.push(std::move(cmd));
    return true;
}

bool Controller::redo() {
    if (redoStack.empty()) {
        return false;
    }

    auto cmd = std::move(redoStack.top());
    redoStack.pop();
    cmd->execute();
    undoStack.push(std::move(cmd));
    return true;
}

bool Controller::canUndo() const {
    return !undoStack.empty();
}

bool Controller::canRedo() const {
    return !redoStack.empty();
}

std::vector<Item> Controller::filterItems(std::shared_ptr<FilterStrategy> strategy) const {
    if (!strategy) {
        return repo->getAllItems();
    }
    return strategy->filter(repo->getAllItems());
}
