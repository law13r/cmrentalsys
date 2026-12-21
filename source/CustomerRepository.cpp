#include "CustomerRepository.h"
#include "DataFormatException.h"
#include "FileStorage.h"
#include "PasswordHasher.h"
#include <algorithm>
#include <utility>

CustomerRepository::CustomerRepository(std::string path) : filePath(std::move(path)) {}

void CustomerRepository::load() {
    items.clear();
    FileStorage::loadRecords(filePath, [this](const std::string& line) {
        Customer c = Customer::deserialize(line);
        if (findById(c.getId()) || findByLogin(c.getLogin()))
            throw DataFormatException("повторяющийся ID или логин клиента");
        items.push_back(std::move(c));
    });
    if (items.empty())
        items.emplace_back(1, "admin", PasswordHasher::hash("admin"), "Администратор", "-", true);
}

void CustomerRepository::save() const {
    std::vector<std::string> lines;
    for (const auto& c : items) lines.push_back(c.serialize());
    FileStorage::writeLines(filePath, lines);
}

const Customer* CustomerRepository::findByLogin(std::string_view login) const {
    for (const auto& c : items) if (c.getLogin() == login) return &c;
    return nullptr;
}

Customer* CustomerRepository::findByLogin(std::string_view login) {
    for (auto& c : items) if (c.getLogin() == login) return &c;
    return nullptr;
}

const Customer* CustomerRepository::findById(int id) const {
    for (const auto& c : items) if (c.getId() == id) return &c;
    return nullptr;
}

Customer* CustomerRepository::findById(int id) {
    for (auto& c : items) if (c.getId() == id) return &c;
    return nullptr;
}

int CustomerRepository::nextId() const {
    int m = 0;
    for (const auto& c : items) m = std::max(m, c.getId());
    return m + 1;
}

void CustomerRepository::add(Customer customer) {
    items.push_back(std::move(customer));
    try {
        save();
    } catch (...) {
        items.pop_back(); // откат: в файл запись не попала
        throw;
    }
}
