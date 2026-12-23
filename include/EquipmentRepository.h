#pragma once
#include "Equipment.h"
#include <memory>
#include <string>
#include <vector>

// Хранилище техники: коллекция в памяти + файл. Бизнес-правил не содержит.
class EquipmentRepository {
    std::vector<std::unique_ptr<Equipment>> items{};
    std::string filePath;

public:
    explicit EquipmentRepository(std::string path);

    // Повреждённые строки пропускаются с предупреждением; FileException при ошибках ввода-вывода
    void load();
    void save() const;

    Equipment* find(int id);
    const Equipment* find(int id) const;
    Equipment& require(int id);               // NotFoundException
    const Equipment& require(int id) const;   // NotFoundException
    int nextId() const;
    const std::vector<std::unique_ptr<Equipment>>& all() const { return items; }

    // Изменяют коллекцию и сразу сохраняют файл; при ошибке сохранения откатывают изменение в памяти
    void add(std::unique_ptr<Equipment> item);
    void remove(int id);                      // NotFoundException, если ID нет
};
