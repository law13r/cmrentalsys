#include "CustomerMenu.h"

CustomerMenu::CustomerMenu(Console& consoleIO, AuthService& authService, RentalService& rentalService,
                           BookingWizard& wizard, const Reports& reportPrinter, const Clock& systemClock)
    : console(consoleIO), auth(authService), rental(rentalService), bookingWizard(wizard),
      reports(reportPrinter), clock(systemClock) {}

void CustomerMenu::returnEquipment() {
    const int customerId = auth.currentUser().getId();
    reports.showCustomerOrders(customerId);
    const int id = console.readInt("ID заказа для возврата или отмены брони (0 - отмена): ", 0, 1000000);
    if (id == 0) return;

    const ReturnOutcome outcome = rental.returnOrder(id, customerId);
    console.out() << (outcome == ReturnOutcome::BookingCancelled ? "Бронь отменена.\n" : "Техника возвращена.\n");
}

void CustomerMenu::show() {
    console.out() << "\n=== Меню клиента: " << auth.currentUser().getLogin() << " ===\n"
                     "1. Каталог техники\n2. Арендовать / забронировать\n3. Мои заказы\n"
                     "4. Вернуть технику / отменить бронь\n5. Календарь занятости\n0. Выйти из аккаунта\n";
    switch (console.readInt("Выбор: ", 0, 5)) {
        case 1: reports.showEquipment(); break;
        case 2: bookingWizard.run(); break;
        case 3: reports.showCustomerOrders(auth.currentUser().getId()); break;
        case 4: returnEquipment(); break;
        case 5: reports.showCalendar(console.readDate("Начиная с даты (Enter - сегодня): ", clock.today())); break;
        default: auth.logout(); break;
    }
}
