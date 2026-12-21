#include "EquipmentFactory.h"
#include "DataFormatException.h"
#include "Parsing.h"
#include "Bulldozer.h"
#include "ConcreteMixer.h"
#include "ConcretePump.h"
#include "Crane.h"
#include "DumpTruck.h"
#include "Excavator.h"
#include "Grader.h"
#include "Loader.h"
#include "Roller.h"
#include "TowerCrane.h"
#include <algorithm>

namespace {

using Extras = std::vector<std::string>;

ExtraField real(std::string label) { return {std::move(label), false, 0.01, 0.0}; }
ExtraField whole(std::string label, int lo, int hi) { return {std::move(label), true, double(lo), double(hi)}; }

double num(const Extras& x, std::size_t i, const char* field) { return parseDouble(x[i], field); }

} // namespace

const std::vector<EquipmentTypeInfo>& EquipmentFactory::types() {
    static const std::vector<EquipmentTypeInfo> registry = {
        {"Excavator", "Экскаватор", {real("Объём ковша, м3")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<Excavator>(c.id, c.name, c.rate, num(x, 0, "объём ковша"), c.available);
         }},
        {"Crane", "Автокран", {real("Грузоподъёмность, т"), real("Длина стрелы, м")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<Crane>(c.id, c.name, c.rate, num(x, 0, "грузоподъёмность"), num(x, 1, "длина стрелы"), c.available);
         }},
        {"Bulldozer", "Бульдозер", {real("Ширина отвала, м"), whole("Мощность, л.с.", 1, 5000)},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<Bulldozer>(c.id, c.name, c.rate, num(x, 0, "ширина отвала"), parseInt(x[1], "мощность"), c.available);
         }},
        {"ConcreteMixer", "Бетономешалка", {real("Объём барабана, м3")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<ConcreteMixer>(c.id, c.name, c.rate, num(x, 0, "объём барабана"), c.available);
         }},
        {"Loader", "Погрузчик", {real("Грузоподъёмность, т")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<Loader>(c.id, c.name, c.rate, num(x, 0, "грузоподъёмность"), c.available);
         }},
        {"DumpTruck", "Самосвал", {real("Грузоподъёмность, т"), real("Объём кузова, м3")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<DumpTruck>(c.id, c.name, c.rate, num(x, 0, "грузоподъёмность"), num(x, 1, "объём кузова"), c.available);
         }},
        {"Grader", "Автогрейдер", {real("Длина отвала, м"), whole("Мощность, л.с.", 1, 5000)},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<Grader>(c.id, c.name, c.rate, num(x, 0, "длина отвала"), parseInt(x[1], "мощность"), c.available);
         }},
        {"Roller", "Дорожный каток", {real("Рабочая масса, т"), real("Ширина вальца, м")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<Roller>(c.id, c.name, c.rate, num(x, 0, "рабочая масса"), num(x, 1, "ширина вальца"), c.available);
         }},
        {"TowerCrane", "Башенный кран", {real("Грузоподъёмность, т"), real("Высота подъёма, м")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<TowerCrane>(c.id, c.name, c.rate, num(x, 0, "грузоподъёмность"), num(x, 1, "высота подъёма"), c.available);
         }},
        {"ConcretePump", "Бетононасос", {real("Длина стрелы, м"), real("Производительность, м3/ч")},
         [](const EquipmentCommonData& c, const Extras& x) -> std::unique_ptr<Equipment> {
             return std::make_unique<ConcretePump>(c.id, c.name, c.rate, num(x, 0, "длина стрелы"), num(x, 1, "производительность"), c.available);
         }},
    };
    return registry;
}

std::unique_ptr<Equipment> EquipmentFactory::deserialize(const std::string& line) {
    const auto f = splitString(line, '|');
    if (f.size() < 6)
        throw DataFormatException("Недостаточно полей в записи о технике");

    const int itemId = parseInt(f[1], "ID");
    const double itemRate = parseDouble(f[3], "тариф");
    const bool itemAvailable = parseBool(f[4], "доступность");

    const auto& registry = types();
    const auto it = std::ranges::find(registry, f[0], &EquipmentTypeInfo::typeName);
    if (it == registry.end())
        throw DataFormatException("Неизвестный тип техники: '" + f[0] + "'");

    if (f.size() < 5 + it->fields.size())
        throw DataFormatException("Недостаточно полей для типа " + it->typeName);

    const Extras extras(f.begin() + 5, f.begin() + 5 + static_cast<std::ptrdiff_t>(it->fields.size()));
    return it->create({itemId, f[2], itemRate, itemAvailable}, extras);
}
