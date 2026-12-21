#pragma once
#include "Equipment.h"
#include "ExtraField.h"
#include <memory>
#include <string>
#include <vector>

// Описание типа техники. Чтобы добавить новый тип, достаточно одной записи в реестре
// (EquipmentFactory.cpp): ни файловый загрузчик, ни меню администратора менять не нужно.
struct EquipmentTypeInfo {
    std::string typeName;               // идентификатор в файле (совпадает с Equipment::getType())
    std::string title;                  // название для меню
    std::vector<ExtraField> fields;     // специфичные поля, в порядке записи в файл
    // Создаёт объект из базовых полей и строкового представления специфичных
    std::unique_ptr<Equipment> (*create)(int id, const std::string& name, double rate, bool available,
                                         const std::vector<std::string>& extras);
};
