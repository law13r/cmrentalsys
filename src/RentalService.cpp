#include "RentalService.h"
#include "BookingLimits.h"
#include "BusinessRuleException.h"
#include "DataFormatException.h"
#include "NotFoundException.h"
#include "ValidationException.h"
#include <format>
#include <utility>

RentalService::RentalService(EquipmentRepository& equipmentRepository, OrderRepository& orderRepository,
                             const AvailabilityService& availabilityService, const Clock& systemClock)
    : equipment(equipmentRepository), orders(orderRepository),
      availability(availabilityService), clock(systemClock) {}

const Equipment& RentalService::requireEquipment(int equipmentId) const {
    return std::as_const(equipment).require(equipmentId);
}

const Order* RentalService::findOrder(int orderId) const {
    for (const auto& o : std::as_const(orders).all())
        if (o.id == orderId) return &o;
    return nullptr;
}

void RentalService::validatePeriod(const Date& start, int days) const {
    if (days < 1 || days > BookingLimits::MaxRentalDays)
        throw ValidationException(std::format("Срок аренды должен быть от 1 до {} суток", BookingLimits::MaxRentalDays));

    const Date today = clock.today();
    if (start < today)
        throw ValidationException("Нельзя оформить аренду на прошедшую дату");
    if (start > today.plusDays(BookingLimits::MaxAdvanceDays))
        throw ValidationException(std::format("Бронировать можно не более чем на {} суток вперёд",
                                              BookingLimits::MaxAdvanceDays));
}

Order RentalService::rent(int customerId, int equipmentId, const Date& start, int days) {
    Equipment& e = equipment.require(equipmentId);
    validatePeriod(start, days);
    if (!availability.isFree(equipmentId, start, days))
        throw BusinessRuleException("Техника занята в выбранный период");

    Order order;
    order.id = orders.nextId();
    order.customerId = customerId;
    order.equipmentId = e.getId();
    order.days = days;
    order.totalCost = e.calculateCost(days);
    order.startDate = start.toString();
    order.returned = false;

    const bool wasAvailable = e.isAvailable();
    orders.add(order);
    e.setAvailable(!availability.isBusyOn(equipmentId, clock.today()));
    try {
        orders.save();
        equipment.save();
    } catch (...) {
        orders.removeLast();    // откат изменений в памяти
        e.setAvailable(wasAvailable);
        throw;
    }
    return order;
}

ReturnOutcome RentalService::returnOrder(int orderId, int customerId) {
    Order* order = orders.findActive(orderId, customerId);
    if (!order)
        throw NotFoundException("Активный заказ с таким ID не найден");

    Equipment* e = equipment.find(order->equipmentId);
    if (!e)
        throw DataFormatException("Техника из заказа не найдена в каталоге — данные повреждены");

    const Date today = clock.today();
    const ReturnOutcome outcome = order->start() > today ? ReturnOutcome::BookingCancelled : ReturnOutcome::Returned;

    const bool wasAvailable = e->isAvailable();
    const double previousCost = order->totalCost;
    if (outcome == ReturnOutcome::BookingCancelled) order->totalCost = 0.0; // отмена не приносит выручки
    order->returned = true; // с этого момента заказ не занимает календарь
    e->setAvailable(!availability.isBusyOn(e->getId(), today));
    try {
        orders.save();
        equipment.save();
    } catch (...) {
        order->returned = false;   // откат изменений в памяти
        order->totalCost = previousCost;
        e->setAvailable(wasAvailable);
        throw;
    }
    return outcome;
}

void RentalService::syncAvailability() const {
    const Date today = clock.today();
    for (const auto& e : equipment.all())
        e->setAvailable(!availability.isBusyOn(e->getId(), today));
}
