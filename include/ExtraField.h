#pragma once
#include <string>

// Описание одного специфичного поля техники — по нему строится интерактивный ввод
struct ExtraField {
    std::string label;     // подсказка при вводе
    bool integer;          // целое (с диапазоном minValue..maxValue) или вещественное (не меньше minValue)
    double minValue;
    double maxValue;
};
