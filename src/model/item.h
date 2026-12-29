#ifndef ITEM_H
#define ITEM_H

#include <QString>

class Item {
private:
    QString name;
    QString type;
    int quantity;
    double price;

public:
    Item(const QString& name = "", const QString& type = "", int quantity = 0, double price = 0.0);

    QString getName() const;
    QString getType() const;
    int getQuantity() const;
    double getPrice() const;

    void setName(const QString& name);
    void setType(const QString& type);
    void setQuantity(int quantity);
    void setPrice(double price);
};

#endif // ITEM_H
