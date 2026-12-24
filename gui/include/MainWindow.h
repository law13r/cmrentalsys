#pragma once
#include "AppContext.h"
#include "BusyPeriod.h"

#include <QMainWindow>
#include <vector>

class AnalyticsPage;
class QDateEdit;
class QLabel;
class QTableWidget;
class QTableWidgetItem;

// Главное окно: набор вкладок зависит от того, клиент вошёл или администратор
class MainWindow : public QMainWindow {
    AppContext& app;
    bool admin;

    QTableWidget* catalogTable = nullptr;
    QTableWidget* ordersTable = nullptr;
    QLabel* revenueLabel = nullptr;
    QTableWidget* customersTable = nullptr;
    QTableWidget* calendarTable = nullptr;
    QDateEdit* calendarFrom = nullptr;
    QLabel* legendLabel = nullptr;
    AnalyticsPage* analyticsPage = nullptr;
    QTableWidget* journalTable = nullptr;

    QWidget* catalogPage();
    QWidget* ordersPage();
    QWidget* calendarPage();

    void refresh(); // перечитывает все таблицы из данных программы
    void refreshCatalog();
    void refreshOrders();
    void refreshCustomers();
    void refreshJournal();
    void refreshCalendar();
    QTableWidgetItem* calendarCell(const std::vector<BusyPeriod>& periods, const Date& day) const;
    QString statusOf(const Order& order) const;
    void returnSelected();
    void removeSelected();
    void showOrder(int orderId); // данные заказа из календаря, только для администратора

public:
    static constexpr int LogoutCode = 1; // код выхода цикла событий: вернуться к окну входа

    explicit MainWindow(AppContext& context);
};
