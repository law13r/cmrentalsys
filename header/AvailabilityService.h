#pragma once
#include "BusyPeriod.h"
#include "Clock.h"
#include "Date.h"
#include "OrderRepository.h"
#include <vector>

// Календарь занятости: отвечает на вопрос «когда эта техника занята и свободна».
// Занимают календарь только невозвращённые заказы; вернув технику раньше срока, клиент освобождает остаток.
class AvailabilityService {
    const OrderRepository& orders;
    const Clock& clock;

public:
    AvailabilityService(const OrderRepository& orderRepository, const Clock& systemClock);

    // Занятые периоды техники по возрастанию даты начала.
    // Если аренда уже началась, а техника не возвращена, она занята как минимум сегодня
    // (в день возврата и при просрочке тоже), поэтому новую аренду «с сегодня» оформить нельзя.
    std::vector<BusyPeriod> busyPeriods(int equipmentId) const;

    bool isBusyOn(int equipmentId, const Date& day) const;

    // Свободна ли техника на все `days` суток, начиная с `from`.
    // Встык можно: если предыдущая аренда заканчивается в день `from`, техника свободна.
    bool isFree(int equipmentId, const Date& from, int days) const;
};
