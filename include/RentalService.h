#pragma once
#include "AvailabilityService.h"
#include "Clock.h"
#include "Date.h"
#include "EquipmentRepository.h"
#include "Order.h"
#include "OrderRepository.h"
#include "ReturnOutcome.h"

// Аренда, бронирование на будущие даты и возврат техники. Операции меняют и технику, и заказы:
// при ошибке сохранения изменения в памяти откатываются.
// Флаг Equipment::isAvailable() означает «свободна прямо сейчас» и всегда выводится из заказов.
class RentalService {
    EquipmentRepository& equipment;
    OrderRepository& orders;
    const AvailabilityService& availability;
    const Clock& clock;

public:
    RentalService(EquipmentRepository& equipmentRepository, OrderRepository& orderRepository,
                  const AvailabilityService& availabilityService, const Clock& systemClock);

    const Equipment& requireEquipment(int equipmentId) const; // NotFoundException

    const Order* findOrder(int orderId) const; // nullptr, если такого заказа нет

    // ValidationException: срок вне 1..365 суток, дата в прошлом или дальше чем на год вперёд
    void validatePeriod(const Date& start, int days) const;

    // Оформляет аренду (start == сегодня) или бронь (start позже). Стоимость считает сама техника
    // и фиксируется в заказе. Исключения: NotFoundException, ValidationException,
    // BusinessRuleException — техника занята в этот период
    Order rent(int customerId, int equipmentId, const Date& start, int days);

    // Возврат техники или отмена ещё не начавшейся брони. Освобождает остаток срока.
    // NotFoundException, если активного заказа этого клиента нет;
    // DataFormatException, если техника из заказа пропала из каталога
    ReturnOutcome returnOrder(int orderId, int customerId);

    // Приводит флаг «свободна сейчас» у всей техники в соответствие с заказами на сегодня.
    // Вызывается после загрузки данных: вчерашняя бронь сегодня могла стать арендой.
    // Сам сервис при этом не меняется — обновляются флаги техники в репозитории.
    void syncAvailability() const;
};
