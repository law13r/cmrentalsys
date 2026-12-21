#pragma once
#include "Order.h"
#include <string>
#include <vector>

// Хранилище заказов: коллекция в памяти + файл.
class OrderRepository {
    std::vector<Order> items{};
    std::string filePath;

public:
    explicit OrderRepository(std::string path);

    void load();
    void save() const;

    int nextId() const;
    const std::vector<Order>& all() const { return items; }
    // Активный (не возвращённый) заказ этого клиента или nullptr
    Order* findActive(int orderId, int customerId);
    // Есть ли у техники невозвращённые заказы (в том числе будущие брони)
    bool hasActiveFor(int equipmentId) const;

    // Операции только в памяти, без сохранения: используются в составных операциях
    // (аренда меняет и заказы, и технику), где сохранение и откат выполняет вызывающий
    void add(const Order& order);
    void removeLast();
};
