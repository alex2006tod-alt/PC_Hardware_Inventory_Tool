#include "command.h"

// ADD
AddCommand::AddCommand(Repository& r, const Item& i) : repo(r), item(i) {}
void AddCommand::execute() { repo.addItem(item); }
void AddCommand::undo() { repo.removeItem(item.getName()); }

// REMOVE
RemoveCommand::RemoveCommand(Repository& r, const Item& i) : repo(r), removedItem(i) {}
void RemoveCommand::execute() { repo.removeItem(removedItem.getName()); }
void RemoveCommand::undo() { repo.addItem(removedItem); }

// UPDATE
UpdateCommand::UpdateCommand(Repository& r, const Item& oldI, const Item& newI)
    : repo(r), oldItem(oldI), newItem(newI) {}
void UpdateCommand::execute() { repo.updateItem(newItem); }
void UpdateCommand::undo() { repo.updateItem(oldItem); }
