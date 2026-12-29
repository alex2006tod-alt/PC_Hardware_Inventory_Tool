#include "controller/command.h"

AddCommand::AddCommand(Repository& repo, const Item& item)
    : repo(repo), item(item) {}

void AddCommand::execute() { repo.addItem(item); }
void AddCommand::undo() { repo.removeItem(item.getName()); }

RemoveCommand::RemoveCommand(Repository& repo, const Item& item)
    : repo(repo), removedItem(item) {}

void RemoveCommand::execute() { repo.removeItem(removedItem.getName()); }
void RemoveCommand::undo() { repo.addItem(removedItem); }

UpdateCommand::UpdateCommand(Repository& repo, const Item& oldItem, const Item& newItem)
    : repo(repo), oldItem(oldItem), newItem(newItem) {}

void UpdateCommand::execute() { repo.updateItem(newItem); }
void UpdateCommand::undo() { repo.updateItem(oldItem); }
