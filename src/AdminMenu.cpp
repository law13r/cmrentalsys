#include "AdminMenu.h"
#include "EquipmentFactory.h"
#include <format>

AdminMenu::AdminMenu(Console& consoleIO, AuthService& authService, CatalogService& catalogService,
                     const Reports& reportPrinter, const Clock& systemClock, const ActionLog& actionLog)
    : console(consoleIO), auth(authService), catalog(catalogService), reports(reportPrinter), clock(systemClock),
      journal(actionLog) {}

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
    journal.record(auth.currentUser().getLogin(), "Добавление техники",
                   std::format("ID {} ({}), {}, тариф {:.2f}", id, name, type.title, rate));
    console.out() << "Техника добавлена (ID " << id << ").\n";
}

void AdminMenu::removeEquipment() {
    reports.showEquipment();
    const int id = console.readInt("ID для удаления (0 - отмена): ", 0, 1000000);
    if (id == 0) return;

    const std::string name = catalog.removeEquipment(id);
    journal.record(auth.currentUser().getLogin(), "Удаление техники", std::format("ID {} ({})", id, name));
    console.out() << "Удалено.\n";
}

void AdminMenu::showJournal() const {
    auto& out = console.out();
    out << "\n--- Журнал действий ---\n";
    const auto entries = journal.entries();
    if (entries.empty()) out << "(пусто)\n";
    for (const auto& line : entries) {
        const auto f = splitString(line, '|');
        if (f.size() < 3) continue; // повреждённая строка
        out << std::format("{} | {} | {}", f[0], f[1], f[2]);
        if (f.size() > 3 && !f[3].empty()) out << " | " << f[3];
        out << "\n";
    }
}

void AdminMenu::show() {
    console.out() << "\n=== Меню администратора ===\n"
                     "1. Каталог техники\n2. Добавить технику\n3. Удалить технику\n"
                     "4. Все заказы\n5. Список клиентов\n6. Календарь занятости\n7. Журнал действий\n0. Выйти из аккаунта\n";
    switch (console.readInt("Выбор: ", 0, 7)) {
        case 1: reports.showEquipment(); break;
        case 2: addEquipment(); break;
        case 3: removeEquipment(); break;
        case 4: reports.showAllOrders(); break;
        case 5: reports.showCustomers(); break;
        case 6: reports.showCalendar(console.readDate("Начиная с даты (Enter - сегодня): ", clock.today())); break;
        case 7: showJournal(); break;
        default:
            journal.record(auth.currentUser().getLogin(), "Выход из аккаунта");
            auth.logout();
            break;
    }
}
