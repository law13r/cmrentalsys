#pragma once
#include "AvailabilityService.h"
#include "Clock.h"
#include "Console.h"
#include "CustomerRepository.h"
#include "Date.h"
#include "EquipmentRepository.h"
#include "Order.h"
#include "OrderRepository.h"
#include <string>

// Табличные выводы данных (каталог, заказы, клиенты, календарь). Только чтение, данные не меняет.
class Reports {
    Console& console;
    const EquipmentRepository& equipment;
    const CustomerRepository& customers;
    const OrderRepository& orders;
    const AvailabilityService& availability;
    const Clock& clock;

    // «возвращена» / «бронь» / «активен» / «просрочен на N дн.»
    std::string statusOf(const Order& order) const;

public:
    static constexpr int CalendarDays = 14;

    Reports(Console& consoleIO, const EquipmentRepository& equipmentRepository,
            const CustomerRepository& customerRepository, const OrderRepository& orderRepository,
            const AvailabilityService& availabilityService, const Clock& systemClock);

    void showEquipment() const;
    void showCustomerOrders(int customerId) const;
    void showAllOrders() const;
    void showCustomers() const;
    // Сетка «техника × дни» на CalendarDays суток начиная с `from`
    void showCalendar(const Date& from) const;
};
