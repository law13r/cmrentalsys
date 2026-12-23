#pragma once
#include "EquipmentFactory.h"
#include "EquipmentRepository.h"
#include "OrderRepository.h"
#include <string>
#include <vector>

// Управление каталогом техники (операции администратора) и связанные бизнес-правила
class CatalogService {
    EquipmentRepository& equipment;
    const OrderRepository& orders;

public:
    CatalogService(EquipmentRepository& equipmentRepository, const OrderRepository& orderRepository);

    // Создаёт технику выбранного типа с новым ID и сохраняет её. Возвращает присвоенный ID.
    // ValidationException / DataFormatException при некорректных значениях
    int addEquipment(const EquipmentTypeInfo& type, const std::string& name, double rate,
                     const std::vector<std::string>& extras);

    // NotFoundException, если ID нет; BusinessRuleException, если у техники есть
    // невозвращённые заказы (аренда или бронь на будущее): иначе они остались бы без техники
    std::string removeEquipment(int id);
};
