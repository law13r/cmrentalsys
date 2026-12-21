#pragma once
#include "Equipment.h"

// Бетононасос: надбавка 10% (бригада и промывка магистралей) + плата за подачу на объект
class ConcretePump : public Equipment {
    double boomLength;    // длина стрелы, м
    double outputPerHour; // производительность, м3/ч

public:
    ConcretePump(int equipmentId, const std::string& equipmentName, double rate, double boom, double output,
                 bool availability = true);

    std::string getType() const override { return "ConcretePump"; }
    std::string getSpecs() const override;
    double calculateCost(int days) const override;
    std::string serializeExtras() const override;
};
