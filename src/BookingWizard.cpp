#include "BookingWizard.h"
#include "BookingLimits.h"
#include <format>

BookingWizard::BookingWizard(Console& consoleIO, AuthService& authService, RentalService& rentalService,
                             const AvailabilityService& availabilityService, const BookingAdvisor& bookingAdvisor,
                             const Reports& reportPrinter, const Clock& systemClock, const ActionLog& actionLog)
    : console(consoleIO), auth(authService), rental(rentalService), availability(availabilityService),
      advisor(bookingAdvisor), reports(reportPrinter), clock(systemClock),
      journal(actionLog) {}

void BookingWizard::printUpcomingBusyPeriods(const Equipment& item) const {
    const Date today = clock.today();
    for (const auto& p : availability.busyPeriods(item.getId())) {
        if (p.to <= today) continue;
        console.out() << std::format("  занято: с {} по {} (заказ #{}{})\n", p.from.toString(),
                                     p.to.plusDays(-1).toString(), p.orderId, p.overdue ? ", просрочен возврат" : "");
    }
}

std::optional<Date> BookingWizard::resolveConflict(const Equipment& item, const Date& start, int days) {
    auto& out = console.out();
    out << "Техника занята в выбранный период.\n";
    printUpcomingBusyPeriods(item);

    if (const auto analogs = advisor.freeAnalogs(item, start, days); !analogs.empty()) {
        out << std::format("Свободна на эти даты техника того же типа ({}):\n", item.getType());
        for (const Equipment* a : analogs)
            out << std::format("  ID {} {} — {:.2f}\n", a->getId(), a->getName(), a->calculateCost(days));
    }

    const auto window = advisor.nearestFreeStart(item.getId(), start, days);
    if (!window) {
        out << "В пределах допустимого срока бронирования свободных окон нет.\n";
        return std::nullopt;
    }
    out << std::format("Ближайшее свободное окно на {} сут.: с {} по {}.\n", days, window->toString(),
                       window->plusDays(days - 1).toString());
    if (console.readLine(std::format("Забронировать с {}? (y/n): ", window->toString())) != "y") {
        out << "Бронирование отменено.\n";
        return std::nullopt;
    }
    return window;
}

void BookingWizard::run() {
    reports.showEquipment();
    const int id = console.readInt("ID техники (0 - отмена): ", 0, 1000000);
    if (id == 0) return;

    const Equipment& item = rental.requireEquipment(id);
    const Date today = clock.today();
    Date start = console.readDate("Дата начала (Enter - сегодня): ", today);
    int days = console.readInt(std::format("Количество суток (1-{}): ", BookingLimits::MaxRentalDays), 1,
                               BookingLimits::MaxRentalDays);
    rental.validatePeriod(start, days);

    if (!availability.isFree(id, start, days)) {
        const auto newStart = resolveConflict(item, start, days);
        if (!newStart) return;
        start = *newStart;
    }

    double cost = item.calculateCost(days);
    console.out() << std::format("Итоговая стоимость: {:.2f}\n", cost);

    if (const auto tip = advisor.cheaperDuration(item, days, start)) {
        console.out() << std::format("Совет: на {} сут. выйдет дешевле — {:.2f} вместо {:.2f} за {} сут. (экономия {:.2f}).\n",
                                     tip->days, tip->cost, tip->baseCost, days, tip->saving());
        if (console.readLine(std::format("Взять {} сут.? (y/n): ", tip->days)) == "y") {
            days = tip->days;
            cost = tip->cost;
            console.out() << std::format("Срок изменён: {} сут., стоимость {:.2f}.\n", days, cost);
        }
    }

    if (console.readLine("Подтвердить аренду? (y/n): ") != "y") {
        console.out() << "Аренда отменена.\n";
        return;
    }

    const Order order = rental.rent(auth.currentUser().getId(), id, start, days);
    journal.record(auth.currentUser().getLogin(), start > today ? "Бронирование" : "Аренда",
                   std::format("заказ #{}, техника ID {} ({}), с {}, {} сут., сумма {:.2f}", order.id, id,
                               item.getName(), order.startDate, order.days, order.totalCost));
    console.out() << (start > today ? "Бронь оформлена.\n" : "Заказ оформлен.\n");
}
