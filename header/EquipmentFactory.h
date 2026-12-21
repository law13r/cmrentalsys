#pragma once
#include "Equipment.h"
#include "EquipmentTypeInfo.h"
#include <memory>
#include <string>
#include <vector>

// Реестр типов техники и создание объектов по записи из файла
class EquipmentFactory {
public:
    static const std::vector<EquipmentTypeInfo>& types();

    // Создаёт технику по строке из файла.
    // Бросает DataFormatException (или ValidationException), если строка повреждена.
    static std::unique_ptr<Equipment> deserialize(const std::string& line);
};
