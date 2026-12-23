#pragma once
#include "ActionLog.h"
#include "AuthService.h"
#include "AvailabilityService.h"
#include "BookingAdvisor.h"
#include "CatalogService.h"
#include "Clock.h"
#include "CustomerRepository.h"
#include "EquipmentRepository.h"
#include "OrderRepository.h"
#include "RentalService.h"
#include "SeedData.h"

#include <QDateTime>

// Дата и время средствами Qt: не зависит от поддержки часовых поясов в компиляторе
class QtClock : public Clock {
public:
    Date today() const override {
        return Date::parse(QDate::currentDate().toString("yyyy-MM-dd").toStdString());
    }
    std::string timestamp() const override {
        return QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss").toStdString();
    }
};

// Оконный аналог RentalSystem: создаёт и связывает компоненты логики.
// Порядок полей важен: компоненты используют ссылки на объявленные выше.
struct AppContext {
    QtClock clock;
    EquipmentRepository equipment{"equipment.txt"};
    CustomerRepository customers{"customers.txt"};
    OrderRepository orders{"orders.txt"};
    ActionLog journal{"journal.txt", clock};
    AuthService auth{customers};
    AvailabilityService availability{orders, clock};
    BookingAdvisor advisor{equipment, availability, clock};
    CatalogService catalog{equipment, orders};
    RentalService rental{equipment, orders, availability, clock};

    void loadAll() {
        SeedData::install("equipment.txt", "customers.txt", "orders.txt");
        equipment.load();
        customers.load();
        orders.load();
        rental.syncAvailability();
    }
    void saveAll() const {
        equipment.save();
        customers.save();
        orders.save();
    }
};
