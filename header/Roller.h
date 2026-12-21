#pragma once
#include "Equipment.h"

// Дорожный каток: минимальный срок аренды — 2 суток (меньший срок оплачивается как 2)
class Roller : public Equipment {
    double operatingWeight; // рабочая масса, т
    double drumWidth;       // ширина вальца, м

public:
    Roller(int equipmentId, const std::string& equipmentName, double rate, double weight, double width,
           bool availability = true);

    std::string getType() const override { return "Roller"; }
    std::string getSpecs() const override;
    double calculateCost(int days) const override;
    std::string serializeExtras() const override;
};
