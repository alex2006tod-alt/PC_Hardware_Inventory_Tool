#include "model/item.h"

Item::Item(const QString& name, const QString& type, int quantity, double price)
    : name(name), type(type), quantity(quantity), price(price) {}

QString Item::getName() const { return name; }
QString Item::getType() const { return type; }
int Item::getQuantity() const { return quantity; }
double Item::getPrice() const { return price; }

void Item::setName(const QString& name) { this->name = name; }
void Item::setType(const QString& type) { this->type = type; }
void Item::setQuantity(int quantity) { this->quantity = quantity; }
void Item::setPrice(double price) { this->price = price; }
