#include "Reports.h"
#include <algorithm>
#include <array>
#include <format>

Reports::Reports(Console& consoleIO, const EquipmentRepository& equipmentRepository,
                 const CustomerRepository& customerRepository, const OrderRepository& orderRepository,
                 const AvailabilityService& availabilityService, const Clock& systemClock)
    : console(consoleIO), equipment(equipmentRepository), customers(customerRepository),
      orders(orderRepository), availability(availabilityService), clock(systemClock) {}

std::string Reports::statusOf(const Order& order) const {
    if (order.returned) return "возвращена";
    const Date today = clock.today();
    if (order.start() > today) return "бронь";
    if (today > order.end()) return std::format("просрочен на {} дн.", order.end().daysUntil(today));
    return "активен";
}

void Reports::showEquipment() const {
    auto& out = console.out();
    out << "\n--- Каталог техники ---\n";
    if (equipment.all().empty()) out << "(пусто)\n";
    for (const auto& e : equipment.all()) e->print(out);
}

void Reports::showCustomerOrders(int customerId) const {
    auto& out = console.out();
    out << "\n--- Мои заказы ---\n";
    bool any = false;
    for (const auto& o : orders.all()) {
        if (o.customerId != customerId) continue;
        out << std::format("Заказ #{} | техника ID {} | {} сут. | {:.2f} | с {} | {}\n",
                           o.id, o.equipmentId, o.days, o.totalCost, o.startDate, statusOf(o));
        any = true;
    }
    if (!any) out << "(нет заказов)\n";
}

void Reports::showAllOrders() const {
    auto& out = console.out();
    out << "\n--- Все заказы ---\n";
    double revenue = 0;
    for (const auto& o : orders.all()) {
        out << std::format("Заказ #{} | клиент ID {} | техника ID {} | {} сут. | {:.2f} | {} | {}\n",
                           o.id, o.customerId, o.equipmentId, o.days, o.totalCost, o.startDate, statusOf(o));
        revenue += o.totalCost;
    }
    out << std::format("Общая сумма заказов: {:.2f}\n", revenue);
}

void Reports::showCustomers() const {
    auto& out = console.out();
    out << "\n--- Клиенты ---\n";
    for (const auto& c : customers.all())
        out << c.getId() << ". " << c.getLogin() << " | " << c.getFullName()
            << " | " << c.getPhone() << (c.isAdmin() ? " [admin]" : "") << "\n";
}

std::string Reports::calendarCell(const std::vector<BusyPeriod>& periods, const Date& day) {
    const auto busy = std::ranges::find_if(periods, [&day](const BusyPeriod& p) { return p.from <= day && day < p.to; });
    if (busy == periods.end()) return " · ";
    return busy->overdue ? " ! " : "██ ";
}

void Reports::showCalendar(const Date& from) const {
    static constexpr std::array<const char*, 8> weekdays = {"", "пн", "вт", "ср", "чт", "пт", "сб", "вс"};
    auto& out = console.out();
    out << std::format("\n--- Календарь занятости: {} — {} ---\n",
                       from.toString(), from.plusDays(CalendarDays - 1).toString());

    if (equipment.all().empty()) {
        out << "(пусто)\n";
        return;
    }

    const std::string indent(26, ' '); // место под «ID и название»
    std::string dates = indent;
    std::string names = indent;
    for (int i = 0; i < CalendarDays; ++i) {
        const Date day = from.plusDays(i);
        dates += std::format("{:>2} ", day.dayOfMonth());
        names += std::string(weekdays[static_cast<std::size_t>(day.isoWeekday())]) + " ";
    }
    out << dates << "\n" << names << "\n";

    for (const auto& e : equipment.all()) {
        const auto periods = availability.busyPeriods(e->getId());
        std::string row = std::format("{:<4}{:<22}", e->getId(), e->getName());
        for (int i = 0; i < CalendarDays; ++i)
            row += calendarCell(periods, from.plusDays(i));
        out << row << "\n";
    }
    out << "██ занято или забронировано   ! просрочен возврат   · свободно\n";
}
