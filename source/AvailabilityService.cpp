#include "AvailabilityService.h"
#include <algorithm>

AvailabilityService::AvailabilityService(const OrderRepository& orderRepository, const Clock& systemClock)
    : orders(orderRepository), clock(systemClock) {}

std::vector<BusyPeriod> AvailabilityService::busyPeriods(int equipmentId) const {
    const Date today = clock.today();
    std::vector<BusyPeriod> result;

    for (const Order& o : orders.all()) {
        if (o.equipmentId != equipmentId || o.returned) continue;

        const auto from = o.start();
        const auto end = o.end();
        auto to = end;
        if (from <= today && end <= today) to = today.plusDays(1); // техника всё ещё у клиента
        result.push_back({from, to, o.id, today > end});
    }
    std::ranges::sort(result, {}, &BusyPeriod::from);
    return result;
}

bool AvailabilityService::isBusyOn(int equipmentId, const Date& day) const {
    const auto periods = busyPeriods(equipmentId);
    return std::ranges::any_of(periods, [&day](const BusyPeriod& p) { return p.from <= day && day < p.to; });
}

bool AvailabilityService::isFree(int equipmentId, const Date& from, int days) const {
    const Date to = from.plusDays(days);
    const auto periods = busyPeriods(equipmentId);
    return std::ranges::none_of(periods, [&from, &to](const BusyPeriod& p) { return p.from < to && from < p.to; });
}
