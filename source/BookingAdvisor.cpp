#include "BookingAdvisor.h"
#include "BookingLimits.h"
#include <algorithm>

BookingAdvisor::BookingAdvisor(const EquipmentRepository& equipmentRepository,
                               const AvailabilityService& availabilityService, const Clock& systemClock)
    : equipment(equipmentRepository), availability(availabilityService), clock(systemClock) {}

std::optional<Date> BookingAdvisor::nearestFreeStart(int equipmentId, const Date& notBefore, int days) const {
    const Date today = clock.today();
    const Date horizon = today.plusDays(BookingLimits::MaxAdvanceDays);
    const auto periods = availability.busyPeriods(equipmentId);

    Date candidate = std::max(notBefore, today);
    while (candidate <= horizon) {
        const Date candidateEnd = candidate.plusDays(days);
        // первый занятый период, мешающий окну [candidate, candidateEnd)
        const auto clash = std::ranges::find_if(periods, [&candidate, &candidateEnd](const BusyPeriod& p) {
            return p.from < candidateEnd && candidate < p.to;
        });
        if (clash == periods.end()) return candidate;
        candidate = clash->to; // раньше конца этого периода окна быть не может
    }
    return std::nullopt;
}

std::vector<const Equipment*> BookingAdvisor::freeAnalogs(const Equipment& item, const Date& start, int days) const {
    std::vector<const Equipment*> result;
    for (const auto& other : equipment.all()) {
        if (other->getId() == item.getId() || other->getType() != item.getType()) continue;
        if (availability.isFree(other->getId(), start, days)) result.push_back(other.get());
    }
    std::ranges::sort(result, [days](const Equipment* a, const Equipment* b) {
        const double ca = a->calculateCost(days);
        const double cb = b->calculateCost(days);
        return ca != cb ? ca < cb : a->getId() < b->getId();
    });
    return result;
}

std::optional<PriceTip> BookingAdvisor::cheaperDuration(const Equipment& item, int days, const Date& start) const {
    const double baseCost = item.calculateCost(days);
    std::optional<PriceTip> best;

    for (int d = days + 1; d <= BookingLimits::MaxRentalDays; ++d) {
        const double cost = item.calculateCost(d);
        if (cost >= baseCost - 0.005) continue;                  // не выгоднее запрошенного
        if (best && cost >= best->cost - 0.005) continue;        // не лучше найденного (при равенстве берём меньший срок)
        if (!availability.isFree(item.getId(), start, d)) continue; // длиннее — но не свободно
        best = PriceTip{d, cost, baseCost};
    }
    return best;
}
