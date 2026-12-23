#include "EquipmentRepository.h"
#include "DataFormatException.h"
#include "EquipmentFactory.h"
#include "FileStorage.h"
#include "NotFoundException.h"
#include <algorithm>
#include <format>
#include <utility>

EquipmentRepository::EquipmentRepository(std::string path) : filePath(std::move(path)) {}

void EquipmentRepository::load() {
    items.clear();
    FileStorage::loadRecords(filePath, [this](const std::string& line) {
        auto item = EquipmentFactory::deserialize(line);
        if (find(item->getId())) throw DataFormatException("повторяющийся ID техники");
        items.push_back(std::move(item));
    });
}

void EquipmentRepository::save() const {
    std::vector<std::string> lines;
    for (const auto& e : items) lines.push_back(e->serialize());
    FileStorage::writeLines(filePath, lines);
}

const Equipment* EquipmentRepository::find(int id) const {
    for (const auto& e : items) if (e->getId() == id) return e.get();
    return nullptr;
}

Equipment* EquipmentRepository::find(int id) {
    for (const auto& e : items) if (e->getId() == id) return e.get();
    return nullptr;
}

const Equipment& EquipmentRepository::require(int id) const {
    const Equipment* e = find(id);
    if (!e) throw NotFoundException(std::format("Техника с ID {} не найдена", id));
    return *e;
}

Equipment& EquipmentRepository::require(int id) {
    Equipment* e = find(id);
    if (!e) throw NotFoundException(std::format("Техника с ID {} не найдена", id));
    return *e;
}

int EquipmentRepository::nextId() const {
    int m = 0;
    for (const auto& e : items) m = std::max(m, e->getId());
    return m + 1;
}

void EquipmentRepository::add(std::unique_ptr<Equipment> item) {
    items.push_back(std::move(item));
    try {
        save();
    } catch (...) {
        items.pop_back(); // откат
        throw;
    }
}

void EquipmentRepository::remove(int id) {
    const auto it = std::ranges::find_if(items,
        [id](const std::unique_ptr<Equipment>& p) { return p->getId() == id; });
    if (it == items.end()) throw NotFoundException(std::format("Техника с ID {} не найдена", id));

    const auto index = it - items.begin();
    std::unique_ptr<Equipment> removed = std::move(*it);
    items.erase(it);
    try {
        save();
    } catch (...) {
        items.insert(items.begin() + index, std::move(removed)); // откат
        throw;
    }
}
