#include "AdminMenu.h"
#include "EquipmentFactory.h"
#include <format>

AdminMenu::AdminMenu(Console& consoleIO, AuthService& authService, CatalogService& catalogService,
                     const Reports& reportPrinter, const Clock& systemClock)
    : console(consoleIO), auth(authService), catalog(catalogService), reports(reportPrinter), clock(systemClock) {}

void AdminMenu::addEquipment() {
    const auto& types = EquipmentFactory::types();
    console.out() << "Тип техники:\n";
    for (std::size_t i = 0; i < types.size(); ++i)
        console.out() << std::format("  {}. {}\n", i + 1, types[i].title);
    const auto& type = types[static_cast<std::size_t>(console.readInt("Выбор: ", 1, static_cast<int>(types.size()))) - 1];

    const std::string name = console.readLine("Название/модель: ");
    const double rate = console.readDouble("Тариф за сутки: ", 0.01);

    std::vector<std::string> extras;
    for (const auto& field : type.fields) {
        const std::string prompt = field.label + ": ";
        if (field.integer)
            extras.push_back(std::to_string(
                console.readInt(prompt, static_cast<int>(field.minValue), static_cast<int>(field.maxValue))));
        else
            extras.push_back(numToString(console.readDouble(prompt, field.minValue)));
    }

    const int id = catalog.addEquipment(type, name, rate, extras);
    console.out() << "Техника добавлена (ID " << id << ").\n";
}

void AdminMenu::removeEquipment() {
    reports.showEquipment();
    const int id = console.readInt("ID для удаления (0 - отмена): ", 0, 1000000);
    if (id == 0) return;

    catalog.removeEquipment(id);
    console.out() << "Удалено.\n";
}

void AdminMenu::show() {
    console.out() << "\n=== Меню администратора ===\n"
                     "1. Каталог техники\n2. Добавить технику\n3. Удалить технику\n"
                     "4. Все заказы\n5. Список клиентов\n6. Календарь занятости\n0. Выйти из аккаунта\n";
    switch (console.readInt("Выбор: ", 0, 6)) {
        case 1: reports.showEquipment(); break;
        case 2: addEquipment(); break;
        case 3: removeEquipment(); break;
        case 4: reports.showAllOrders(); break;
        case 5: reports.showCustomers(); break;
        case 6: reports.showCalendar(console.readDate("Начиная с даты (Enter - сегодня): ", clock.today())); break;
        default: auth.logout(); break;
    }
}
