#include "item.h"

Item::Item(const QString& name, const QString& type, int quantity, double price)
    : name(name), type(type), quantity(quantity), price(price) {}

QString Item::getName() const { return name; }
QString Item::getType() const { return type; }
int Item::getQuantity() const { return quantity; }
double Item::getPrice() const { return price; }

void Item::setName(const QString& n) { name = n; }
void Item::setType(const QString& t) { type = t; }
void Item::setQuantity(int q) { quantity = q; }
void Item::setPrice(double p) { price = p; }
