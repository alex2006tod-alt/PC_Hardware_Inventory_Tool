#include "filterstrategy.h"

// FilterByType
FilterByType::FilterByType(const QString& t) : type(t) {}
std::vector<Item> FilterByType::filter(const std::vector<Item>& items) const {
    std::vector<Item> result;
    for (const auto& item : items)
        if (item.getType() == type)
            result.push_back(item);
    return result;
}

// FilterByMinQuantity
FilterByMinQuantity::FilterByMinQuantity(int min) : minQuantity(min) {}
std::vector<Item> FilterByMinQuantity::filter(const std::vector<Item>& items) const {
    std::vector<Item> result;
    for (const auto& item : items)
        if (item.getQuantity() >= minQuantity)
            result.push_back(item);
    return result;
}

// FilterByMaxPrice
FilterByMaxPrice::FilterByMaxPrice(double max) : maxPrice(max) {}
std::vector<Item> FilterByMaxPrice::filter(const std::vector<Item>& items) const {
    std::vector<Item> result;
    for (const auto& item : items)
        if (item.getPrice() <= maxPrice)
            result.push_back(item);
    return result;
}

// FilterAND
void FilterAND::addFilter(std::shared_ptr<FilterStrategy> filter) {
    filters.push_back(filter);
}
std::vector<Item> FilterAND::filter(const std::vector<Item>& items) const {
    std::vector<Item> result = items;
    for (const auto& filter : filters)
        result = filter->filter(result);
    return result;
}

// FilterOR
void FilterOR::addFilter(std::shared_ptr<FilterStrategy> filter) {
    filters.push_back(filter);
}
std::vector<Item> FilterOR::filter(const std::vector<Item>& items) const {
    std::vector<Item> result;
    for (const auto& filter : filters) {
        auto sub = filter->filter(items);
        for (const auto& item : sub)
            if (std::find_if(result.begin(), result.end(), [&](const Item& i) { return i.getName() == item.getName(); }) == result.end())
                result.push_back(item);
    }
    return result;
}
