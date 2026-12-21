#pragma once
#include "Equipment.h"

// Башенный кран: фиксированная плата за монтаж и демонтаж, скидка 10% на аренду от 30 суток
class TowerCrane : public Equipment {
    double liftCapacity; // грузоподъёмность, т
    double hookHeight;   // высота подъёма крюка, м

public:
    TowerCrane(int equipmentId, const std::string& equipmentName, double rate, double capacity, double height,
               bool availability = true);

    std::string getType() const override { return "TowerCrane"; }
    std::string getSpecs() const override;
    double calculateCost(int days) const override;
    std::string serializeExtras() const override;
};
