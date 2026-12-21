#include "DumpTruck.h"

DumpTruck::DumpTruck(int equipmentId, const std::string& equipmentName, double rate, double capacity, double volume,
                     bool availability)
    : Equipment(equipmentId, equipmentName, rate, availability), loadCapacity(capacity), bodyVolume(volume) {
    requirePositive(loadCapacity, "грузоподъёмность");
    requirePositive(bodyVolume, "объём кузова");
}

std::string DumpTruck::getSpecs() const {
    return numToString(loadCapacity) + " т, кузов " + numToString(bodyVolume) + " м3";
}

double DumpTruck::calculateCost(int days) const {
    requireValidDays(days);
    double cost = getDailyRate() * days;
    if (days >= 21) cost *= 0.88;
    else if (days >= 7) cost *= 0.95;
    return cost;
}

std::string DumpTruck::serializeExtras() const {
    return numToString(loadCapacity) + "|" + numToString(bodyVolume);
}
