#pragma once
#include "ActionLog.h"
#include "AuthService.h"
#include "AvailabilityService.h"
#include "BookingAdvisor.h"
#include "Clock.h"
#include "Console.h"
#include "RentalService.h"
#include "Reports.h"
#include <optional>

// Диалог «Арендовать / забронировать»: выбор техники, дат и срока с подсказками.
// Если техника занята, предлагает ближайшее свободное окно и свободные аналоги;
// если более длинный срок выйдет дешевле, подсказывает это.
class BookingWizard {
    Console& console;
    AuthService& auth;
    RentalService& rental;
    const AvailabilityService& availability;
    const BookingAdvisor& advisor;
    const Reports& reports;
    const Clock& clock;
    const ActionLog& journal;

    void printUpcomingBusyPeriods(const Equipment& item) const;
    // Объясняет конфликт и предлагает выход. Возвращает новую дату начала, если клиент согласился на другое окно
    std::optional<Date> resolveConflict(const Equipment& item, const Date& start, int days);

public:
    // Компоненты, которыми пользуется диалог; должны жить дольше него
    struct Services {
        Console& console;
        AuthService& auth;
        RentalService& rental;
        const AvailabilityService& availability;
        const BookingAdvisor& advisor;
        const Reports& reports;
        const Clock& clock;
        const ActionLog& journal;
    };

    explicit BookingWizard(const Services& services);

    void run();
};
