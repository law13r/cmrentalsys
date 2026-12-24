#include "MainWindow.h"
#include "AnalyticsPage.h"
#include "Dialogs.h"
#include "EquipmentFactory.h"
#include "HazardStripe.h"
#include "RentalException.h"
#include "Theme.h"
#include "Ui.h"

#include <QApplication>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <format>

using Ui::qs;

namespace {
constexpr int CalendarDays = 14;

QWidget* padded(QWidget* content) {
    auto* page = Ui::make<QWidget>();
    auto* layout = Ui::make<QVBoxLayout>(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->addWidget(content);
    return page;
}

// цвет текста в ячейках столбца, равных указанному значению
void paint(const QTableWidget* table, int column, const QString& prefix, const QColor& color) {
    for (int row = 0; row < table->rowCount(); ++row)
        if (auto* cell = table->item(row, column); cell->text().startsWith(prefix)) cell->setForeground(color);
}
}

MainWindow::MainWindow(AppContext& context) : app(context), admin(context.auth.currentUser().isAdmin()) {
    const QString login = qs(app.auth.currentUser().getLogin());
    setWindowTitle("Белобог Строительная Техника — " + login);
    resize(1100, 600);

    auto* tabs = Ui::make<QTabWidget>();
    tabs->addTab(catalogPage(), "Каталог");
    tabs->addTab(ordersPage(), admin ? "Все заказы" : "Мои заказы");
    tabs->addTab(calendarPage(), "Календарь занятости");
    if (admin) {
        customersTable = Ui::makeTable({"ID", "Логин", "ФИО", "Телефон", "Роль"});
        tabs->addTab(padded(customersTable), "Клиенты");
        journalTable = Ui::makeTable({"Когда", "Кто", "Действие", "Подробности"});
        journalTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        journalTable->horizontalHeader()->setStretchLastSection(true);
        tabs->addTab(padded(journalTable), "Журнал действий");
        analyticsPage = Ui::make<AnalyticsPage>(app);
        tabs->addTab(analyticsPage, "Аналитика");
    }

    auto* logout = Ui::button("Выйти из аккаунта", "link");
    connect(logout, &QPushButton::clicked, this, [this] {
        app.journal.record(app.auth.currentUser().getLogin(), "Выход из аккаунта");
        app.auth.logout();
        QApplication::exit(LogoutCode);
    });
    auto* theme = Ui::button(Theme::toggleText(), "link");
    connect(theme, &QPushButton::clicked, this, [this, theme] {
        Theme::toggle(*qApp);
        theme->setText(Theme::toggleText());
        refresh(); // цвета ячеек и легенды задаются при заполнении таблиц
    });
    auto* profile = Ui::button("Профиль", "link");
    connect(profile, &QPushButton::clicked, this, [this] {
        if (Dialogs::editProfile(this, app)) refresh();
    });
    auto* corner = Ui::make<QWidget>();
    auto* cornerLayout = Ui::make<QHBoxLayout>(corner);
    cornerLayout->setContentsMargins(0, 6, 16, 6);
    cornerLayout->addWidget(theme);
    cornerLayout->addWidget(profile);
    cornerLayout->addWidget(logout);
    tabs->setCornerWidget(corner);
    auto* central = Ui::make<QWidget>();
    auto* centralLayout = Ui::make<QVBoxLayout>(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(Ui::make<HazardStripe>());
    centralLayout->addWidget(tabs);
    setCentralWidget(central);

    connect(tabs, &QTabWidget::currentChanged, this, [this] { refresh(); });
    refresh();
}

QWidget* MainWindow::catalogPage() {
    auto* page = Ui::make<QWidget>();
    auto* layout = Ui::make<QVBoxLayout>(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);
    catalogTable = Ui::makeTable({"ID", "Тип", "Название", "Характеристики", "Тариф/сутки", "Наличие"});
    layout->addWidget(catalogTable);

    auto* buttons = Ui::make<QHBoxLayout>();
    buttons->addStretch();
    if (admin) {
        auto* add = Ui::button("Добавить технику", "primary");
        auto* remove = Ui::button("Удалить выбранную", "danger");
        connect(add, &QPushButton::clicked, this, [this] {
            if (Dialogs::addEquipment(this, app)) refresh();
        });
        connect(remove, &QPushButton::clicked, this, [this] { removeSelected(); });
        buttons->addWidget(add);
        buttons->addWidget(remove);
    } else {
        auto* rent = Ui::button("Арендовать / забронировать", "primary");
        connect(rent, &QPushButton::clicked, this, [this] {
            const int id = Ui::selectedId(catalogTable);
            if (id == 0) QMessageBox::information(this, "Выбор", "Сначала выберите технику в таблице.");
            else if (Dialogs::book(this, app, id)) refresh();
        });
        buttons->addWidget(rent);
    }
    layout->addLayout(buttons);
    return page;
}

QWidget* MainWindow::ordersPage() {
    auto* page = Ui::make<QWidget>();
    auto* layout = Ui::make<QVBoxLayout>(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);
    ordersTable = Ui::makeTable({"Заказ", "Клиент", "Техника", "С даты", "Суток", "Сумма", "Статус"});
    layout->addWidget(ordersTable);

    auto* bottom = Ui::make<QHBoxLayout>();
    revenueLabel = Ui::make<QLabel>();
    bottom->addWidget(revenueLabel);
    bottom->addStretch();
    if (!admin) {
        auto* giveBack = Ui::button("Вернуть технику / отменить бронь", "primary");
        connect(giveBack, &QPushButton::clicked, this, [this] { returnSelected(); });
        bottom->addWidget(giveBack);
    }
    layout->addLayout(bottom);
    return page;
}

QWidget* MainWindow::calendarPage() {
    auto* page = Ui::make<QWidget>();
    auto* layout = Ui::make<QVBoxLayout>(page);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);
    auto* top = Ui::make<QHBoxLayout>();
    calendarFrom = Ui::make<QDateEdit>(Ui::toQDate(app.clock.today()));
    calendarFrom->setDisplayFormat("dd.MM.yyyy");
    calendarFrom->setCalendarPopup(true);
    connect(calendarFrom, &QDateEdit::dateChanged, this, [this] { refreshCalendar(); });
    top->addWidget(Ui::make<QLabel>("Начиная с:"));
    top->addWidget(calendarFrom);
    top->addStretch();
    legendLabel = Ui::make<QLabel>();
    top->addWidget(legendLabel);
    layout->addLayout(top);
    calendarTable = Ui::make<QTableWidget>();
    calendarTable->setFocusPolicy(Qt::NoFocus);
    calendarTable->verticalHeader()->setDefaultSectionSize(38);
    calendarTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    calendarTable->setSelectionMode(QAbstractItemView::NoSelection);
    if (admin) {
        connect(calendarTable, &QTableWidget::cellClicked, this, [this](int row, int column) {
            const auto* cell = calendarTable->item(row, column);
            if (const int id = cell ? cell->data(Qt::UserRole).toInt() : 0; id != 0) showOrder(id);
        });
    }
    layout->addWidget(calendarTable);
    return page;
}

QString MainWindow::statusOf(const Order& order) const {
    if (order.returned) return "ВОЗВРАЩЕНА";
    const Date today = app.clock.today();
    if (order.start() > today) return "БРОНЬ";
    if (today > order.end()) return QString("ПРОСРОЧЕН НА %1 ДН.").arg(order.end().daysUntil(today));
    return "АКТИВЕН";
}

void MainWindow::refresh() {
    try {
        app.rental.syncAvailability(); // дата могла смениться, пока окно открыто
        refreshCatalog();
        refreshOrders();
        refreshCalendar();
        if (admin) {
            analyticsPage->refresh();
            refreshCustomers();
            refreshJournal();
        }
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
}

void MainWindow::refreshCatalog() {
    catalogTable->setRowCount(0);
    for (const auto& e : app.equipment.all())
        Ui::addRow(catalogTable, {QString::number(e->getId()), qs(e->getType()), qs(e->getName()),
                                  qs(e->getSpecs()), Ui::money(e->getDailyRate()),
                                  e->isAvailable() ? "СВОБОДНА" : "ЗАНЯТА"});
    // вместо внутреннего имени типа показываем русское название
    for (int row = 0; row < catalogTable->rowCount(); ++row) {
        auto* cell = catalogTable->item(row, 1);
        for (const auto& type : EquipmentFactory::types())
            if (cell->text() == qs(type.typeName)) cell->setText(qs(type.title));
    }

    const Theme::Colors colors = Theme::colors();
    paint(catalogTable, 5, "СВОБОДНА", colors.success);
    paint(catalogTable, 5, "ЗАНЯТА", colors.danger);
}

void MainWindow::refreshOrders() {
    const Theme::Colors colors = Theme::colors();
    const int userId = app.auth.currentUser().getId();
    double total = 0;
    ordersTable->setRowCount(0);
    for (const auto& o : app.orders.all()) {
        if (!admin && o.customerId != userId) continue;
        const Customer* c = app.customers.findById(o.customerId);
        const Equipment* e = app.equipment.find(o.equipmentId);
        Ui::addRow(ordersTable, {QString::number(o.id), c ? qs(c->getLogin()) : QString::number(o.customerId),
                                 e ? qs(e->getName()) : QString("ID %1 (удалена)").arg(o.equipmentId),
                                 qs(o.startDate), QString::number(o.days), Ui::money(o.totalCost), statusOf(o)});
        total += o.totalCost;
    }
    paint(ordersTable, 6, "АКТИВЕН", colors.accentText);
    paint(ordersTable, 6, "БРОНЬ", colors.muted);
    paint(ordersTable, 6, "ВОЗВРАЩЕН", colors.success);
    paint(ordersTable, 6, "ПРОСРОЧЕН", colors.danger);
    revenueLabel->setVisible(admin);
    revenueLabel->setText("Общая сумма заказов: " + Ui::money(total));
}

void MainWindow::refreshCustomers() {
    customersTable->setRowCount(0);
    for (const auto& c : app.customers.all())
        Ui::addRow(customersTable, {QString::number(c.getId()), qs(c.getLogin()), qs(c.getFullName()),
                                    qs(c.getPhone()), c.isAdmin() ? "администратор" : "клиент"});
}

void MainWindow::refreshJournal() {
    journalTable->setRowCount(0);
    for (const auto& line : app.journal.entries()) {
        const auto f = splitString(line, '|');
        if (f.size() < 3) continue;
        Ui::addRow(journalTable, {qs(f[0]), qs(f[1]), qs(f[2]), f.size() > 3 ? qs(f[3]) : QString()});
    }
}

void MainWindow::refreshCalendar() {
    const Date from = Ui::toDate(calendarFrom->date());
    const auto& items = app.equipment.all();
    const Theme::Colors colors = Theme::colors();
    legendLabel->setText(QString("<span style='color:%1'>■</span> занято&nbsp;&nbsp; "
                                 "<span style='color:%2'>■</span> просрочен возврат&nbsp;&nbsp; "
                                 "пустая ячейка — свободно")
                             .arg(colors.busy.name(), colors.overdue.name()));
    calendarTable->clear();
    calendarTable->setRowCount(static_cast<int>(items.size()));
    calendarTable->setColumnCount(CalendarDays);

    QStringList days;
    QStringList names;
    for (int i = 0; i < CalendarDays; ++i)
        days << Ui::toQDate(from.plusDays(i)).toString("dd.MM");
    for (const auto& e : items)
        names << QString("%1. %2").arg(e->getId()).arg(qs(e->getName()));
    calendarTable->setHorizontalHeaderLabels(days);
    calendarTable->setVerticalHeaderLabels(names);
    calendarTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    for (int row = 0; row < static_cast<int>(items.size()); ++row) {
        const auto periods = app.availability.busyPeriods(items[static_cast<std::size_t>(row)]->getId());
        for (int col = 0; col < CalendarDays; ++col)
            calendarTable->setItem(row, col, calendarCell(periods, from.plusDays(col)));
    }
}

QTableWidgetItem* MainWindow::calendarCell(const std::vector<BusyPeriod>& periods, const Date& day) const {
    auto* cell = Ui::make<QTableWidgetItem>();
    const auto busy = std::ranges::find_if(periods, [&day](const BusyPeriod& p) {
        return p.from <= day && day < p.to;
    });
    if (busy == periods.end()) return cell;

    const Theme::Colors colors = Theme::colors();
    cell->setBackground(busy->overdue ? colors.overdue : colors.busy);
    if (admin) {
        cell->setToolTip(QString("Заказ #%1").arg(busy->orderId));
        cell->setData(Qt::UserRole, busy->orderId);
    }
    return cell;
}

void MainWindow::showOrder(int orderId) {
    try {
        const Order* o = app.rental.findOrder(orderId);
        if (!o) return;
        const Customer* c = app.customers.findById(o->customerId);
        const Equipment* e = app.equipment.find(o->equipmentId);

        QStringList lines;
        lines << "Клиент: " + (c ? QString("%1 (%2)").arg(qs(c->getFullName()), qs(c->getLogin()))
                                 : QString("ID %1").arg(o->customerId));
        if (c) lines << "Телефон: " + qs(c->getPhone());
        lines << "Техника: " + (e ? qs(e->getName()) : QString("ID %1 (удалена)").arg(o->equipmentId));
        lines << "Начало: " + Ui::toQDate(o->start()).toString("dd.MM.yyyy");
        lines << "Возврат: " + Ui::toQDate(o->end()).toString("dd.MM.yyyy");
        lines << QString("Суток: %1").arg(o->days);
        lines << "Сумма: " + Ui::money(o->totalCost);
        lines << "Статус: " + statusOf(*o);

        QMessageBox box(QMessageBox::NoIcon, QString("Заказ #%1").arg(orderId), lines.join('\n'),
                        QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText); // ФИО и названия не должны читаться как разметка
        box.exec();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
}

void MainWindow::returnSelected() {
    const int id = Ui::selectedId(ordersTable);
    if (id == 0) {
        QMessageBox::information(this, "Выбор", "Сначала выберите заказ в таблице.");
        return;
    }
    if (!Ui::ask(this, QString("Вернуть технику или отменить бронь по заказу #%1?").arg(id))) return;
    try {
        const ReturnOutcome outcome = app.rental.returnOrder(id, app.auth.currentUser().getId());
        const bool cancelled = outcome == ReturnOutcome::BookingCancelled;
        if (const Order* o = app.rental.findOrder(id))
            app.journal.record(app.auth.currentUser().getLogin(), cancelled ? "Отмена брони" : "Возврат техники",
                               std::format("заказ #{}, техника ID {} ({}), с {}, {} сут.", o->id, o->equipmentId,
                                           app.rental.requireEquipment(o->equipmentId).getName(), o->startDate,
                                           o->days));
        QMessageBox::information(this, "Готово", cancelled ? "Бронь отменена." : "Техника возвращена.");
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
    refresh();
}

void MainWindow::removeSelected() {
    const int id = Ui::selectedId(catalogTable);
    if (id == 0) {
        QMessageBox::information(this, "Выбор", "Сначала выберите технику в таблице.");
        return;
    }
    if (!Ui::ask(this, QString("Удалить технику с ID %1?").arg(id))) return;
    try {
        const std::string name = app.catalog.removeEquipment(id);
        app.journal.record(app.auth.currentUser().getLogin(), "Удаление техники",
                           std::format("ID {} ({})", id, name));
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
    refresh();
}
