#ifndef FILTERSTRATEGY_H
#define FILTERSTRATEGY_H

#include "model/item.h"
#include <vector>
#include <memory>

class FilterStrategy {
public:
    virtual ~FilterStrategy() = default;
    virtual std::vector<Item> filter(const std::vector<Item>& items) const = 0;
};

class FilterByType : public FilterStrategy {
    QString type;
public:
    explicit FilterByType(const QString& type);
    std::vector<Item> filter(const std::vector<Item>& items) const override;
};

class FilterByMinQuantity : public FilterStrategy {
    int minQuantity;
public:
    explicit FilterByMinQuantity(int min);
    std::vector<Item> filter(const std::vector<Item>& items) const override;
};

class FilterByMaxPrice : public FilterStrategy {
    double maxPrice;
public:
    explicit FilterByMaxPrice(double max);
    std::vector<Item> filter(const std::vector<Item>& items) const override;
};

class FilterAND : public FilterStrategy {
    std::vector<std::shared_ptr<FilterStrategy>> filters;
public:
    void addFilter(std::shared_ptr<FilterStrategy> filter);
    std::vector<Item> filter(const std::vector<Item>& items) const override;
};

class FilterOR : public FilterStrategy {
    std::vector<std::shared_ptr<FilterStrategy>> filters;
public:
    void addFilter(std::shared_ptr<FilterStrategy> filter);
    std::vector<Item> filter(const std::vector<Item>& items) const override;
};

#endif // FILTERSTRATEGY_H
