#pragma once
#include "ValidationException.h"
#include <cmath>
#include <format>
#include <string_view>

// Вспомогательные проверки значений: при нарушении бросают ValidationException

inline void requirePositive(double value, std::string_view field) {
    if (!std::isfinite(value) || value <= 0.0)
        throw ValidationException(std::format("Поле «{}» должно быть больше нуля", field));
}

inline void requireNotEmpty(std::string_view value, std::string_view field) {
    if (value.empty())
        throw ValidationException(std::format("Поле «{}» не должно быть пустым", field));
}

inline void requireValidDays(int days) {
    if (days <= 0)
        throw ValidationException("Срок аренды должен быть не менее одних суток");
}
