#pragma once
#include "Equipment.h"

// Самосвал: скидка 5% от 7 суток, 12% от 21 суток
class DumpTruck : public Equipment {
    double loadCapacity; // грузоподъёмность, т
    double bodyVolume;   // объём кузова, м3

public:
    DumpTruck(int equipmentId, const std::string& equipmentName, double rate, double capacity, double volume,
              bool availability = true);

    std::string getType() const override { return "DumpTruck"; }
    std::string getSpecs() const override;
    double calculateCost(int days) const override;
    std::string serializeExtras() const override;
};
