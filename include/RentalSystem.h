#pragma once
#include "ActionLog.h"
#include "AdminMenu.h"
#include "AuthService.h"
#include "AvailabilityService.h"
#include "BookingAdvisor.h"
#include "BookingWizard.h"
#include "CatalogService.h"
#include "Clock.h"
#include "Console.h"
#include "CustomerMenu.h"
#include "CustomerRepository.h"
#include "EquipmentRepository.h"
#include "GuestMenu.h"
#include "OrderRepository.h"
#include "RentalService.h"
#include "Reports.h"
#include <string>

// Корень приложения: создаёт и связывает компоненты, загружает/сохраняет данные, ведёт главный цикл.
// Сама логики аренды, ввода-вывода и работы с файлами не содержит.
// Порядок объявления полей важен: компоненты используют ссылки на ранее созданные.
class RentalSystem {
    Console console;
    Clock clock;

    std::string equipmentFile;
    std::string customersFile;
    std::string ordersFile;

    EquipmentRepository equipment;
    CustomerRepository customers;
    OrderRepository orders;
    ActionLog journal;

    AuthService auth;
    AvailabilityService availability;
    BookingAdvisor advisor;
    CatalogService catalog;
    RentalService rental;
    Reports reports;
    BookingWizard bookingWizard;

    GuestMenu guestMenu;
    CustomerMenu customerMenu;
    AdminMenu adminMenu;

public:
    explicit RentalSystem(const std::string& equipmentPath = "equipment.txt",
                          const std::string& customersPath = "customers.txt",
                          const std::string& ordersPath = "orders.txt",
                          const std::string& journalPath = "journal.txt");

    // Компоненты хранят ссылки друг на друга, поэтому копирование запрещено
    RentalSystem(const RentalSystem&) = delete;
    RentalSystem& operator=(const RentalSystem&) = delete;

    void loadAll();
    void saveAll() const;
    void run(); // главный цикл программы
};
