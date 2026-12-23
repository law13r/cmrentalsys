#include "CatalogService.h"
#include "BusinessRuleException.h"

CatalogService::CatalogService(EquipmentRepository& equipmentRepository, const OrderRepository& orderRepository)
    : equipment(equipmentRepository), orders(orderRepository) {}

int CatalogService::addEquipment(const EquipmentTypeInfo& type, const std::string& name, double rate,
                                 const std::vector<std::string>& extras) {
    const int id = equipment.nextId();
    equipment.add(type.create({id, name, rate, true}, extras));
    return id;
}

std::string CatalogService::removeEquipment(int id) {
    const std::string name = equipment.require(id).getName(); // NotFoundException, если ID нет
    if (orders.hasActiveFor(id))
        throw BusinessRuleException("Нельзя удалить технику: есть активные аренды или брони");
    equipment.remove(id);
    return name;
}
