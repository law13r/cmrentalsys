#pragma once
#include "Date.h"
#include <string>

// Источник текущей даты. Вынесен в класс, чтобы в тестах время можно было подменить
// (наследник переопределяет today()), а бизнес-логика не обращалась к системным часам напрямую.
class Clock {
public:
    virtual ~Clock() = default;

    // Сегодняшняя дата по местному времени. RentalException, если часовой пояс недоступен.
    virtual Date today() const;

    // Текущие местные дата и время «ГГГГ-ММ-ДД чч:мм:сс» — для журнала действий
    virtual std::string timestamp() const;
};
