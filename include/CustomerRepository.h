#pragma once
#include "Customer.h"
#include <string>
#include <string_view>
#include <vector>

// Хранилище клиентов: коллекция в памяти + файл.
class CustomerRepository {
    std::vector<Customer> items{};
    std::string filePath;

public:
    explicit CustomerRepository(std::string path);

    // Если клиентов нет — создаётся администратор по умолчанию (admin / admin)
    void load();
    void save() const;

    Customer* findByLogin(std::string_view login);
    const Customer* findByLogin(std::string_view login) const;
    Customer* findById(int id);
    const Customer* findById(int id) const;
    int nextId() const;
    const std::vector<Customer>& all() const { return items; }

    // Добавляет и сразу сохраняет файл; при ошибке сохранения откатывает изменение в памяти
    void add(Customer customer);

    // Заменяет запись с тем же ID и сразу сохраняет файл; при ошибке сохранения откатывает изменение
    // NotFoundException, если клиента с таким ID нет
    void update(const Customer& customer);
};
