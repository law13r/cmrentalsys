#pragma once
#include <string>

// Поля, общие для любой техники; остальное зависит от типа и приходит отдельно (extras)
struct EquipmentCommonData {
    int id;
    std::string name;
    double rate;     // тариф за сутки
    bool available;
};
