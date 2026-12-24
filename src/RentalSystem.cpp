#include "RentalSystem.h"
#include "InputClosedException.h"
#include "RentalException.h"
#include "SeedData.h"

RentalSystem::RentalSystem(const std::string& equipmentPath,
                           const std::string& customersPath,
                           const std::string& ordersPath,
                           const std::string& journalPath)
    : equipmentFile(equipmentPath), customersFile(customersPath), ordersFile(ordersPath),
      equipment(equipmentPath), customers(customersPath), orders(ordersPath), journal(journalPath, clock),
      auth(customers), availability(orders, clock), advisor(equipment, availability, clock),
      catalog(equipment, orders), rental(equipment, orders, availability, clock),
      reports(console, equipment, customers, orders, availability, clock),
      bookingWizard({console, auth, rental, availability, advisor, reports, clock, journal}),
      guestMenu(console, auth, journal),
      customerMenu(console, auth, rental, bookingWizard, reports, clock, journal),
      adminMenu(console, auth, catalog, reports, clock, journal) {}

void RentalSystem::loadAll() {
    equipment.load();
    customers.load();
    orders.load();
    rental.syncAvailability(); // флаг «свободна сейчас» выводится из заказов на сегодняшнюю дату
}

void RentalSystem::saveAll() const {
    equipment.save();
    customers.save();
    orders.save();
}

void RentalSystem::run() {
    // Если данные не удалось прочитать, продолжать нельзя: последующее сохранение затёрло бы файлы
    try {
        SeedData::install(equipmentFile, customersFile, ordersFile);
        loadAll();
    } catch (const RentalException& e) {
        console.err() << "Критическая ошибка загрузки данных: " << e.what() << "\n";
        return;
    }

    bool running = true;
    while (running) {
        try {
            if (!auth.isLoggedIn()) running = guestMenu.show();
            else if (auth.currentUser().isAdmin()) adminMenu.show();
            else customerMenu.show();
        } catch (const InputClosedException&) {
            console.out() << "\nВвод завершён, выход из программы.\n";
            running = false;
        } catch (const RentalException& e) {
            console.err() << "Ошибка: " << e.what() << "\n";
        }
    }

    try {
        saveAll();
    } catch (const RentalException& e) {
        console.err() << "Не удалось сохранить данные при выходе: " << e.what() << "\n";
    }
}
