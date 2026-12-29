#ifndef COMMAND_H
#define COMMAND_H

#include "item.h"
#include "repository.h"
#include <memory>

class Command {
public:
    virtual ~Command() = default;
    virtual void execute() = 0;
    virtual void undo() = 0;
};

class AddCommand : public Command {
    Repository& repo;
    Item item;
public:
    AddCommand(Repository& r, const Item& i);
    void execute() override;
    void undo() override;
};

class RemoveCommand : public Command {
    Repository& repo;
    Item removedItem;
public:
    RemoveCommand(Repository& r, const Item& i);
    void execute() override;
    void undo() override;
};

class UpdateCommand : public Command {
    Repository& repo;
    Item oldItem, newItem;
public:
    UpdateCommand(Repository& r, const Item& oldItem, const Item& newItem);
    void execute() override;
    void undo() override;
};

#endif // COMMAND_H
