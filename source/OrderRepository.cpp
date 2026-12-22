#include "OrderRepository.h"
#include "DataFormatException.h"
#include "FileStorage.h"
#include <algorithm>
#include <memory>
#include <utility>

OrderRepository::OrderRepository(std::string path) : filePath(std::move(path)) {}

void OrderRepository::load() {
    items.clear();
    FileStorage::loadRecords(filePath, [this](const std::string& line) {
        Order o = Order::deserialize(line);
        if (std::ranges::any_of(items, [&o](const Order& other) { return other.id == o.id; }))
            throw DataFormatException("повторяющийся ID заказа");
        items.push_back(o);
    });
}

void OrderRepository::save() const {
    std::vector<std::string> lines;
    for (const auto& o : items) lines.push_back(o.serialize());
    FileStorage::writeLines(filePath, lines);
}

int OrderRepository::nextId() const {
    int m = 0;
    for (const auto& o : items) m = std::max(m, o.id);
    return m + 1;
}

Order* OrderRepository::findActive(int orderId, int customerId) {
    const auto it = std::ranges::find_if(items, [orderId, customerId](const Order& o) {
        return o.id == orderId && o.customerId == customerId && !o.returned;
    });
    return it == items.end() ? nullptr : std::to_address(it);
}

bool OrderRepository::hasActiveFor(int equipmentId) const {
    return std::ranges::any_of(items, [equipmentId](const Order& o) {
        return o.equipmentId == equipmentId && !o.returned;
    });
}

void OrderRepository::add(const Order& order) { items.push_back(order); }

void OrderRepository::removeLast() { items.pop_back(); }
