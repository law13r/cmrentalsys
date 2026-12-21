#include "TowerCrane.h"

TowerCrane::TowerCrane(int equipmentId, const std::string& equipmentName, double rate, double capacity, double height,
                       bool availability)
    : Equipment(equipmentId, equipmentName, rate, availability), liftCapacity(capacity), hookHeight(height) {
    requirePositive(liftCapacity, "грузоподъёмность");
    requirePositive(hookHeight, "высота подъёма");
}

std::string TowerCrane::getSpecs() const {
    return numToString(liftCapacity) + " т, высота " + numToString(hookHeight) + " м";
}

double TowerCrane::calculateCost(int days) const {
    requireValidDays(days);
    const double assemblyFee = 3000.0; // монтаж + демонтаж
    double rent = getDailyRate() * days;
    if (days >= 30) rent *= 0.90;
    return rent + assemblyFee;
}

std::string TowerCrane::serializeExtras() const {
    return numToString(liftCapacity) + "|" + numToString(hookHeight);
}
