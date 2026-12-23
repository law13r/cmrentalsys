#pragma once
#include "AvailabilityService.h"
#include "Clock.h"
#include "Date.h"
#include "Equipment.h"
#include "EquipmentRepository.h"
#include "PriceTip.h"
#include <optional>
#include <vector>

// Подсказки при бронировании. Работают через виртуальный Equipment::calculateCost,
// поэтому автоматически учитывают скидки и надбавки любых типов техники, в том числе будущих.
class BookingAdvisor {
    const EquipmentRepository& equipment;
    const AvailabilityService& availability;
    const Clock& clock;

public:
    BookingAdvisor(const EquipmentRepository& equipmentRepository, const AvailabilityService& availabilityService,
                   const Clock& systemClock);

    // Самая ранняя дата не раньше `notBefore`, с которой техника свободна `days` суток подряд.
    // nullopt, если такого окна нет в пределах допустимого горизонта бронирования.
    std::optional<Date> nearestFreeStart(int equipmentId, const Date& notBefore, int days) const;

    // Свободная на эти даты техника того же типа, от дешёвой к дорогой
    std::vector<const Equipment*> freeAnalogs(const Equipment& item, const Date& start, int days) const;

    // Если более длинная аренда с той же даты старта (и свободная) стоит дешевле запрошенной, возвращает
    // самый выгодный вариант. Бывает из-за скидок «от N суток»: например, 14 суток дешевле, чем 13.
    std::optional<PriceTip> cheaperDuration(const Equipment& item, int days, const Date& start) const;
};
