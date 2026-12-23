#include "Analytics.h"
#include "ValidationException.h"

Analytics::Analytics(const OrderRepository& orderRepository, const Clock& systemClock)
    : orders(orderRepository), clock(systemClock) {}

RevenueSummary Analytics::summarize(const Date& from, const Date& to) const {
    if (from > to) throw ValidationException("Начало периода позже его конца");

    RevenueSummary result;
    const Date today = clock.today();
    for (const auto& o : orders.all()) {
        const Date start = o.start();
        if (start < from || start > to || o.totalCost <= 0.0) continue; // отменённые брони имеют сумму 0
        if (start > today) {
            result.expected += o.totalCost;
            ++result.bookings;
        } else {
            result.revenue += o.totalCost;
            ++result.rentals;
            result.byEquipment[o.equipmentId] += o.totalCost;
            ++result.countByEquipment[o.equipmentId];
        }
    }
    return result;
}
