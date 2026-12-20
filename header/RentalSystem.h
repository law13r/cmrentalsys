#pragma once
#include "Customer.h"
#include "Equipment.h"
#include "Order.h"
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class RentalSystem {
    std::vector<std::unique_ptr<Equipment>> equipment{};
    std::vector<Customer> customers{};
    std::vector<Order> orders{};
    Customer* current = nullptr; // авторизованный пользователь

    std::string equipmentFile;
    std::string customersFile;
    std::string ordersFile;

    // Работа с файлами (FileException при ошибках ввода-вывода;
    // повреждённые строки пропускаются с предупреждением)
    void loadEquipment();
    void loadCustomers();
    void loadOrders();
    void saveEquipment() const;
    void saveCustomers() const;
    void saveOrders() const;

    // Поиск
    Equipment* findEquipment(int id);
    Equipment& requireEquipment(int id);               // NotFoundException
    Customer* findCustomerByLogin(std::string_view loginName);
    Customer* findCustomerById(int id);
    int nextEquipmentId() const;
    int nextCustomerId() const;
    int nextOrderId() const;

    // Операции (при ошибках бросают исключения, обрабатываются в run())
    void registerCustomer();
    void login();
    void showEquipment(bool onlyAvailable) const;
    void rentEquipment();
    void returnEquipment();
    void showMyOrders() const;
    void showAllOrders() const;
    void addEquipment();
    void removeEquipment();
    void showCustomers() const;

    // Меню
    bool guestMenu();   // false — пользователь выбрал выход
    void customerMenu();
    void adminMenu();

public:
    explicit RentalSystem(const std::string& equipmentPath = "equipment.txt",
                           const std::string& customersPath = "customers.txt",
                           const std::string& ordersPath = "orders.txt");

    // Система хранит указатель на текущего пользователя, поэтому копирование запрещено
    RentalSystem(const RentalSystem&) = delete;
    RentalSystem& operator=(const RentalSystem&) = delete;

    void loadAll();
    void saveAll() const;
    void run(); // главный цикл программы
};
